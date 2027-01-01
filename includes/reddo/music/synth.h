// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// synth.h: the sound of the module (canvas.h) with the recordings of a sound set (tones.h). Each partial that plays has
// a voice. A voice reads its recording at the pitch of its key, filters it, and puts its level and its pan on it. Then
// its sound goes to the output, to the reverb and to the chorus.
//
// The work is in whole numbers alone. Thus the same song gives the same samples on each system (synth.c, synth_voice.c,
// synth_effect.c)
#ifndef REDDO_SYNTH_H
#define REDDO_SYNTH_H
#include "canvas.h"
#include "tones.h"

// the frames of a second, and the frames between two looks at the controllers
#define SYNTH_RATE 48000u
#define SYNTH_BLOCK 64u
#define SYNTH_SIDES 2u
// the words that have a bit for each program
#define SYNTH_ABSENT_WORDS (CANVAS_KEYS / 64u)
// a level, a gain and a ratio of 1 have this many bits after the point
#define SYNTH_ONE_BITS 24u
// the cents of a pitch and of a level have 8 bits after the point. A level of 6.02 dB is 1200 cents, as an octave is
#define SYNTH_CENT 256
// the cents of 1/100 dB of a level with 8 bits after the point, in 1/1000. A dB is 1200 / 6.0206 cents
#define SYNTH_CENTIBEL_CENTS 510250

// The buses of a block: the output and what goes to the two effects. A sample of 24 bits has room for the sum of all
#define SYNTH_BUS_OUT 0u
#define SYNTH_BUS_REVERB 1u
#define SYNTH_BUS_CHORUS 2u
#define SYNTH_BUSES 3u

// the lines of the reverb and their bytes, and those of the delay before it and of the chorus, each a power of two
#define SYNTH_LINES 8u
#define SYNTH_LINE_FRAMES 8192u
#define SYNTH_SMEARS 3u
#define SYNTH_SMEAR_FRAMES 1024u
#define SYNTH_ECHO_FRAMES 32768u
#define SYNTH_CHORUS_FRAMES 4096u

// A voice: its note, its zone and its recording, EMBED_NULL for a voice that does not play. `begun` is that of its
// partial. `at` is the place in the recording, with 32 bits after the point.
//
// `fall` is how far the envelope is below its top, in cents. `sound_for` counts the frames of the voice, and
// `risen` those before its end. The gains are those at the end of the last block, and the next block goes from them to
// its own. `glide` is the way to the pitch of the key, in cents. The last are the values that the filter keeps for each
// side.
//
// `waits` is the zone of a live note whose recording is not there yet, in the file `file`. Its voice begins when the
// recording comes
typedef struct
{
    const ToneZone *zone;
    const ToneSample *sample;
    embed_u64 begun;
    embed_u64 at;
    embed_u32 part;
    embed_u32 key;
    embed_u32 velocity;
    embed_u32 drums;
    embed_i32 volume;
    embed_i32 cutoff;
    embed_u32 released;
    embed_u32 looped;
    embed_i64 fall;
    embed_u64 sound_for;
    embed_u64 risen;
    embed_u32 wave;
    embed_i32 glide;
    embed_i32 pan;
    embed_i64 gain[SYNTH_BUSES][SYNTH_SIDES];
    embed_i64 kept[SYNTH_SIDES][2];
    const ToneZone *waits;
    embed_u32 file;
} SynthVoice;

// the reverb and the chorus: their lines, the place of the next frame in each of them, and what their filters keep
typedef struct
{
    embed_i32 line[SYNTH_LINES][SYNTH_LINE_FRAMES];
    embed_i32 smear[SYNTH_SMEARS][SYNTH_SMEAR_FRAMES];
    embed_i32 echo[SYNTH_ECHO_FRAMES];
    embed_i32 chorus[SYNTH_CHORUS_FRAMES];
    embed_i64 damped[SYNTH_LINES];
    embed_i64 entry[SYNTH_SIDES];
    embed_i64 chorus_entry;
    embed_u32 at;
    embed_u32 wave;
} SynthEffect;

// The module with its sound. `tail` has the voices of the notes that stopped before their end, which fade in a moment.
// `key` is the last key of each part, for the glide of the next one.
//
// `absent` has a bit for each program, and then for each drum set, that a note needed and the set does not have. The
// program 0 is the top bit of the first word. `turn` counts the notes of each key of each file of the set. `unread` is
// the first recording that did not read, in the file `unread_file`.
//
// `live` is 1 for a module under the hands of a person, which never waits for a file. `workers` is the count of the
// threads that play its voices, where 0 and 1 are the thread of the call. The sound is the same for each count
typedef struct
{
    Canvas canvas;
    ToneSet *set;
    SynthVoice voice[CANVAS_PARTIALS];
    SynthVoice tail[CANVAS_PARTIALS];
    embed_u32 key[CANVAS_PARTS];
    embed_u64 absent[2][SYNTH_ABSENT_WORDS];
    embed_u32 turn[TONE_FILES][TONE_KEYS];
    const ToneSample *unread;
    embed_u32 unread_file;
    embed_u32 live;
    embed_u32 workers;
    SynthEffect effect;
    embed_i64 bus[SYNTH_BUSES][SYNTH_SIDES][SYNTH_BLOCK];
} Synth;

// `synth` as it is after its power goes on, with the sounds of `set`
void synth_begun(Synth *synth, ToneSet *set);
// The message of a channel, and an exclusive message, as canvas.h takes them
void synth_message(Synth *synth, embed_u32 status, embed_u32 first, embed_u32 second);
int synth_exclusive(Synth *synth, const embed_u8 *bytes, embed_u32 length);
// The next `count` frames of the sound into `out`, the left and then the right sample of each. A sample at the full
// level of 24 bits is 2^23, and a loud song can go past it
void synth_played(Synth *synth, embed_i32 *out, embed_u32 count);
// whether a voice of `synth` plays now
int synth_sounds(const Synth *synth);

// 2^(cents / 1200) with SYNTH_ONE_BITS after the point, for `cents` in 1/SYNTH_CENT of a cent. It is 0 far below, and
// it stays at 2^14 above
embed_i64 synth_ratio(embed_i64 cents);
// The way back from synth_ratio: the cents of `value` above 1, in 1/SYNTH_CENT of a cent. It is 0 for 0 too
embed_i32 synth_level(embed_u64 value);
// the sine of the angle `angle`, a whole turn in 32 bits, in 1/32768
embed_i32 synth_sine(embed_u32 angle);
// the cutoff `hertz` as cents above 16 Hz
embed_i32 synth_cutoff(embed_u32 hertz);
// The next `count` frames of `voice` of `synth` onto the buses `bus`, SYNTH_BLOCK at most. `fades` is 1 for a voice
// that stops at once. The answer is 0 for a voice that came to its end
int synth_voice_played(const Synth *synth, SynthVoice *voice, embed_i64 (*bus)[SYNTH_SIDES][SYNTH_BLOCK],
                       embed_u32 count, int fades);
// the two effects with what the voices put on their buses, onto the bus of the output
void synth_effects_played(Synth *synth, embed_u32 count);

#endif

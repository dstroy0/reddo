// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// synth_test.c: the check of the sound of the module. Its tables come again from their formulas. A recording at its own
// pitch comes back sample for sample at its level, and an octave above it each second sample does.
//
// Loops, the end of a note, the pans and the loss of a partial have a case each. The effects stay in range and fall
// silent. Last, a MIDI file goes into a WAV file, whose first note is at its exact frame
#include "../../../../../../includes/reddo/music/render.h"
#include "../../../../../../includes/reddo/music/synth_tables.h"
#include "../../../../../../includes/reddo/music/voice_tables.h"
#include "memoria_operor/memoria_operor.h"
#include "song_files.h"

#define PI 3.14159265358979323846
#define SOUND_FRAMES 3000u
#define FLAT_FRAMES 200u
#define LOOP_START 100u
#define LOOP_END 1299u
#define PLAY_FRAMES 96000u

static Synth s_synth;
static ToneSet s_set;
static char s_refused[TONE_PATH_BYTES];
static short s_sound[SOUND_FRAMES * 2u];
static embed_i32 s_out[PLAY_FRAMES * 2u];
static embed_i32 s_again[PLAY_FRAMES * 2u];
static MusicRender s_render;

// the sine of `angle` and 2 to the power `power`, from their series
static double sine_of(double angle)
{
    double term = angle;
    double sum = angle;
    for (embed_u32 at = 1u; at < 30u; at += 1u)
    {
        term *= -angle * angle / ((2.0 * at) * ((2.0 * at) + 1.0));
        sum += term;
    }
    return sum;
}

static double power_of(double power)
{
    double whole = 1.0;
    double rest = power;
    while (rest >= 1.0)
    {
        whole *= 2.0;
        rest -= 1.0;
    }
    double term = 1.0;
    double sum = 1.0;
    for (embed_u32 at = 1u; at < 30u; at += 1u)
    {
        term *= rest * 0.69314718055994530942 / at;
        sum += term;
    }
    return whole * sum;
}

static int near(double value, double wanted, double apart)
{
    return ((value - wanted) <= apart) && ((wanted - value) <= apart);
}

static void tables_checked(void)
{
    int right = 1;
    for (embed_u32 at = 0u; at < 12u; at += 1u)
    {
        right = right && near(s_semitones[at], power_of(at / 12.0) * 1073741824.0, 0.6);
    }
    for (embed_u32 at = 0u; at < 100u; at += 1u)
    {
        right = right && near(s_cents[at], power_of(at / 1200.0) * 1073741824.0, 0.6);
    }
    for (embed_u32 at = 0u; at < SYNTH_SINES; at += 1u)
    {
        right = right && near(s_sines[at], sine_of(PI * at / 128.0) * 32768.0, 0.6);
    }
    check_that(right, "the tables of the ratios and of the sine come from their formulas");
    right = 1;
    for (embed_u32 at = 0u; at < VOICE_CUTOFFS; at += 1u)
    {
        const double hertz = 16.0 * power_of(at / 12.0);
        const double angle = PI * ((hertz < 23000.0) ? hertz : 23000.0) / 48000.0;
        right = right && near(s_cutoffs[at], sine_of(angle) / sine_of(angle + (PI / 2.0)) * 16777216.0, 1.0);
    }
    check_that(right, "the table of the cutoffs comes from its formula");
    right = 1;
    for (embed_u32 row = 0u; row <= VOICE_PHASES; row += 1u)
    {
        double weight[VOICE_TAPS];
        double sum = 0.0;
        embed_i32 total = 0;
        for (embed_u32 tap = 0u; tap < VOICE_TAPS; tap += 1u)
        {
            const double place = tap - 7.0 - (row / 256.0);
            const double window = 0.42 + (0.5 * sine_of((PI * place / 8.0) + (PI / 2.0))) +
                                  (0.08 * sine_of((PI * place / 4.0) + (PI / 2.0)));
            const int inside = (place > -8.0) && (place < 8.0);
            weight[tap] =
                near(place, 0.0, 0.0001) ? 1.0 : (inside ? (sine_of(PI * place) / (PI * place) * window) : 0.0);
            sum += weight[tap];
            total += s_taps[row][tap];
        }
        right = right && (total == 16384);
        for (embed_u32 tap = 0u; tap < VOICE_TAPS; tap += 1u)
        {
            // the largest weight of a row takes the rest of its sum
            right = right && near(s_taps[row][tap], weight[tap] / sum * 16384.0, 8.0);
        }
    }
    check_that(right, "the weights between two samples come from their formula, and each row has the same sum");
    check_that((synth_ratio(0) == (1LL << 24u)) && (synth_ratio(1200 * SYNTH_CENT) == (2LL << 24u)) &&
                   (synth_ratio(-1200 * SYNTH_CENT) == (1LL << 23u)) && (synth_ratio(-40000LL * SYNTH_CENT) == 0) &&
                   (synth_ratio(90000LL * SYNTH_CENT) == (1LL << 38u)) && (synth_sine(0u) == 0) &&
                   (synth_sine(1u << 30u) == 32768) && (synth_sine(3u << 30u) == -32768),
               "an octave is a ratio of two, and the sine has its four edges");
}

static void control(embed_u32 number, embed_u32 value)
{
    synth_message(&s_synth, 0xb0u, number, value);
}

// The module new, with the program `program`, all of its level and no effect
static void begun(embed_u32 program)
{
    synth_begun(&s_synth, &s_set);
    synth_message(&s_synth, 0xc0u, program, 0u);
    control(7u, 127u);
    control(91u, 0u);
}

static void note(embed_u32 key, embed_u32 velocity)
{
    synth_message(&s_synth, 0x90u, key, velocity);
}

static embed_i32 sound_at(embed_u32 frame, embed_u32 side)
{
    return (embed_i32)s_sound[(frame * 2u) + side] * 256;
}

// the sample `value` at the pan 64 and the level 1, as a voice gives it
static embed_i32 middled(embed_i32 value)
{
    // the pan of the middle is the ninth of its table
    const embed_i64 gain = ((1LL << 24u) * s_pans[8]) >> 15u;
    return (embed_i32)((value * gain) >> 24u);
}

static int silent(const embed_i32 *out, embed_u32 from, embed_u32 to)
{
    int right = 1;
    for (embed_u32 at = from * 2u; at < (to * 2u); at += 1u)
    {
        right = right && (out[at] == 0);
    }
    return right;
}

static void sounds_made(void)
{
    for (embed_u32 at = 0u; at < SOUND_FRAMES; at += 1u)
    {
        // a tone and its third on the two sides, inside 16 bits
        s_sound[at * 2u] = (short)(12000.0 * sine_of(PI * (double)(at % 96u) / 48.0));
        s_sound[(at * 2u) + 1u] = (short)(9000.0 * sine_of(PI * (double)(at % 120u) / 60.0));
    }
    flac_file("tone.flac", s_sound, SOUND_FRAMES);
    static short s_flat[FLAT_FRAMES * 2u];
    for (embed_u32 at = 0u; at < (FLAT_FRAMES * 2u); at += 1u)
    {
        s_flat[at] = 8000;
    }
    flac_file("flat.flac", s_flat, FLAT_FRAMES);
    text_file("plain.sfz", "<region> sample=tone.flac pitch_keycenter=60\n");
    text_file("loop.sfz", "<region> sample=tone.flac pitch_keycenter=60 loop_mode=loop_continuous loop_start=100 "
                          "loop_end=1299 ampeg_release=0.1\n");
    text_file("shot.sfz", "<region> sample=tone.flac pitch_keycenter=60 loop_mode=one_shot\n");
    text_file("flat.sfz", "<region> sample=flat.flac pitch_keycenter=60 loop_mode=loop_continuous loop_start=0 "
                          "loop_end=199 ampeg_attack=0.005 ampeg_release=0.05 volume=-24\n");
    text_file("falls.sfz", "<region> sample=flat.flac pitch_keycenter=60 loop_mode=loop_continuous loop_start=0 "
                           "loop_end=199 ampeg_hold=0.1 ampeg_decay=1 ampeg_sustain=25\n");
    // a rise of 10 each frame, whose loop goes back from its top to its middle
    static short s_rise[FLAT_FRAMES * 2u];
    for (embed_u32 at = 0u; at < FLAT_FRAMES; at += 1u)
    {
        // the last value is below 32768
        s_rise[at * 2u] = (short)(at * 10u);
        s_rise[(at * 2u) + 1u] = (short)(at * 10u);
    }
    flac_file("rise.flac", s_rise, FLAT_FRAMES);
    text_file("fades.sfz", "<region> sample=rise.flac pitch_keycenter=60 loop_mode=loop_continuous loop_start=100 "
                           "loop_end=199 loop_crossfade=0.001\n");
    text_file("pair.sfz", "<global> pitch_keycenter=60 loop_mode=loop_continuous loop_start=100 loop_end=1299\n"
                          "<region> sample=tone.flac pan=-100\n<region> sample=tone.flac tune=1200 pan=100\n");
    text_file("absent.sfz", "<region> sample=none.flac\n");
    text_file("turns.sfz", "<global> pitch_keycenter=60 seq_length=2\n<region> sample=tone.flac seq_position=1\n"
                           "<region> sample=rise.flac seq_position=2\n");
    text_file("set.txt",
              "sounds 1\ntone 1 0 plain.sfz\ntone 2 0 loop.sfz\ntone 3 0 shot.sfz\ntone 4 0 flat.sfz\n"
              "tone 5 0 absent.sfz\ntone 6 0 falls.sfz\ntone 7 0 fades.sfz\ntone 8 0 pair.sfz\ntone 9 0 turns.sfz\n");
    char path[PATH_MAX_LEN];
    embed_u32 line = 0u;
    check_that(tones_read(&s_set, file_path("set.txt", path), s_refused, &line) == TONES_READ, "the set reads");
}

// The module begins a song with the first of the zones that take turns. Another song with the same set left no turn
static void turns_checked(void)
{
    int right = 1;
    for (embed_u32 song = 0u; song < 3u; song += 1u)
    {
        begun(8u);
        note(60u, 127u);
        synth_played(&s_synth, s_out, 64u);
        for (embed_u32 at = 0u; at < 64u; at += 1u)
        {
            right = right && (s_out[at * 2u] == middled(sound_at(at, 0u)));
        }
    }
    check_that(right, "each song begins with the first of the zones that take turns");
}

static void pitch_checked(void)
{
    begun(0u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, SOUND_FRAMES + 1000u);
    int right = 1;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        right = right && (s_out[at] == middled(sound_at(at / 2u, at % 2u)));
    }
    check_that(right, "a recording at its own pitch comes back sample for sample");
    check_that(silent(s_out, SOUND_FRAMES, SOUND_FRAMES + 1000u) && !synth_sounds(&s_synth) &&
                   (s_synth.canvas.partial[0].state == CANVAS_FREE),
               "the end of the recording gives the partial back");
    begun(0u);
    note(72u, 127u);
    synth_played(&s_synth, s_out, SOUND_FRAMES);
    right = 1;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES / 2u); at += 1u)
    {
        right = right && (s_out[at * 2u] == middled(sound_at(at * 2u, 0u)));
    }
    check_that(right && silent(s_out, SOUND_FRAMES / 2u, SOUND_FRAMES),
               "an octave above it, each second sample comes back in half of the time");
    // a fifth of equal steps above the right tone of 400 Hz, whose loop has whole waves, is 599.3 Hz
    begun(1u);
    note(67u, 127u);
    synth_played(&s_synth, s_out, 48000u);
    embed_u32 rounds = 0u;
    for (embed_u32 at = 1u; at < 48000u; at += 1u)
    {
        rounds += ((s_out[(at * 2u) - 1u] < 0) && (s_out[(at * 2u) + 1u] >= 0)) ? 1u : 0u;
    }
    check_that((rounds >= 598u) && (rounds <= 600u), "a fifth above it has 599 waves in a second");
}

static void levels_checked(void)
{
    begun(1u);
    control(10u, 1u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 480u);
    int left = 1;
    for (embed_u32 at = 0u; at < 480u; at += 1u)
    {
        left = left && (s_out[(at * 2u) + 1u] < 40000) && (s_out[(at * 2u) + 1u] > -40000);
    }
    begun(1u);
    control(10u, 127u);
    note(60u, 127u);
    synth_played(&s_synth, s_again, 480u);
    int right = 1;
    for (embed_u32 at = 0u; at < 480u; at += 1u)
    {
        right = right && (s_again[at * 2u] == 0);
    }
    check_that(left && right && (s_out[24u * 2u] > 2000000) && (s_again[(30u * 2u) + 1u] > 2000000),
               "the ends of the pan leave one side alone");
    begun(1u);
    control(7u, 64u);
    note(60u, 127u);
    synth_played(&s_synth, s_again, 480u);
    // the square of 64 / 127 goes down to a whole step of 127
    const double share = (double)s_again[24u * 2u] / middled(sound_at(24u, 0u));
    begun(1u);
    control(7u, 10u);
    note(60u, 127u);
    synth_played(&s_synth, s_again, 480u);
    check_that(near(share, 32.0 / 127.0, 0.0001) && silent(s_again, 0u, 480u),
               "the level goes with the square of the volume in 127 steps, and a volume of 10 is silent");
}

static void loops_checked(void)
{
    begun(1u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, PLAY_FRAMES / 2u);
    int right = 1;
    for (embed_u32 at = 0u; at < (PLAY_FRAMES / 2u); at += 1u)
    {
        const embed_u32 round = LOOP_END + 1u - LOOP_START;
        const embed_u32 from = (at <= LOOP_END) ? at : (LOOP_START + ((at - LOOP_START) % round));
        right = right && (s_out[at * 2u] == middled(sound_at(from, 0u))) &&
                (s_out[(at * 2u) + 1u] == middled(sound_at(from, 1u)));
    }
    check_that(right, "a loop goes round with no change of a sample");
    // The crossfade of 48 frames goes from the frame 152 to the end at 200, where the frame 100 comes next. In its
    // middle the sound is halfway from the frame 176 to the frame 76
    begun(6u);
    note(60u, 127u);
    synth_played(&s_synth, s_again, 480u);
    check_that((s_again[151u * 2u] == middled(1510 * 256)) &&
                   near((double)s_again[176u * 2u] / middled(1260 * 256), 1.0, 0.001) &&
                   near((double)s_again[199u * 2u] / middled(1011 * 256), 1.0, 0.005) &&
                   (s_again[200u * 2u] == middled(1000 * 256)) && (s_again[210u * 2u] == middled(1100 * 256)),
               "a loop with a crossfade goes over into its start");
    begun(1u);
    note(60u, 127u);
    synth_played(&s_synth, s_again, PLAY_FRAMES / 2u);
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, 9600u);
    embed_i32 early = 0;
    embed_i32 late = 0;
    for (embed_u32 at = 0u; at < 480u; at += 1u)
    {
        early = (s_out[at * 2u] > early) ? s_out[at * 2u] : early;
        late = (s_out[(at + 4320u) * 2u] > late) ? s_out[(at + 4320u) * 2u] : late;
    }
    check_that((early > (late * 500)) && !synth_sounds(&s_synth), "a note falls to its end in the time of its release");
    begun(2u);
    note(60u, 127u);
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, SOUND_FRAMES);
    right = 1;
    for (embed_u32 at = 0u; at < SOUND_FRAMES; at += 1u)
    {
        right = right && (s_out[at * 2u] == middled(sound_at(at, 0u)));
    }
    check_that(right, "a one shot plays to its end after the key goes up");
}

// the waves of the side `side` in the `count` frames of s_out
static embed_u32 waves_counted(embed_u32 count, embed_u32 side)
{
    embed_u32 waves = 0u;
    for (embed_u32 at = 1u; at < count; at += 1u)
    {
        waves += ((s_out[((at - 1u) * 2u) + side] < 0) && (s_out[(at * 2u) + side] >= 0)) ? 1u : 0u;
    }
    return waves;
}

// the waves of the right side in the next `count` frames
static embed_u32 waves_played(embed_u32 count)
{
    synth_played(&s_synth, s_out, count);
    return waves_counted(count, 1u);
}

static void moves_checked(void)
{
    begun(1u);
    synth_message(&s_synth, 0xe0u, 127u, 127u);
    note(60u, 127u);
    const embed_u32 up = waves_played(48000u);
    synth_message(&s_synth, 0xe0u, 0u, 0u);
    const embed_u32 down = waves_played(48000u);
    // two semitones round 400 Hz: 449.0 Hz and 356.4 Hz
    check_that((up >= 448u) && (up <= 450u) && (down >= 355u) && (down <= 358u),
               "the bend goes two semitones up and down");
    begun(5u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 48000u);
    const embed_i32 whole = middled(8000 * 256);
    check_that((s_out[2000] == whole) && (s_out[4799u * 2u] == whole) && (s_out[9600u * 2u] < whole) &&
                   near((double)s_out[47999u * 2u] / whole, 0.25, 0.005),
               "a note stays at its top for the hold and then falls to its sustain");
}

// a control `number` of the tone of the part, with no number of the manual that it registers, set to `value`
static void tone_control(embed_u32 number, embed_u32 value)
{
    control(99u, 1u);
    control(98u, number);
    control(6u, value);
}

// the frames until the first sample of the left side past `level`, or `count`
static embed_u32 frames_until(embed_i32 level, embed_u32 count)
{
    embed_u32 at = 0u;
    while ((at < count) && (s_out[at * 2u] < level))
    {
        at += 1u;
    }
    return at;
}

static void controls_checked(void)
{
    // the step 13 of the attack is 324 ms for a tone with none, in a straight line
    begun(5u);
    tone_control(0x63u, 77u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 24000u);
    const embed_i32 whole = middled(8000 * 256);
    const embed_u32 quarter = frames_until(whole / 4, 24000u);
    const embed_u32 most = frames_until((whole / 4) * 3, 24000u);
    check_that((quarter > 3750u) && (quarter < 4030u) && (most > 11500u) && (most < 11800u),
               "a change of the attack goes along the measured times");
    // The release of 0.1 s is 133 ms for 96 dB. Its step is 4.27, and 13 steps on it is 834 ms: 11.5 dB in 100 ms
    begun(1u);
    tone_control(0x66u, 77u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 4800u);
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, 9600u);
    embed_i32 early = 0;
    embed_i32 late = 0;
    for (embed_u32 at = 0u; at < 480u; at += 1u)
    {
        early = (s_out[at * 2u] > early) ? s_out[at * 2u] : early;
        late = (s_out[(at + 4800u) * 2u] > late) ? s_out[(at + 4800u) * 2u] : late;
    }
    check_that(near((double)late / early, 0.2657, 0.005), "a change of the release goes along the measured times");
    // a note that ends in its attack falls 10.1 dB in 200 ms, and its attack does not go on
    begun(5u);
    tone_control(0x63u, 77u);
    tone_control(0x66u, 90u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 4800u);
    const embed_i32 reached = s_out[4799u * 2u];
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, 9600u);
    check_that(near((double)s_out[9599u * 2u] / reached, 0.313, 0.005),
               "a note that ends in its attack goes no higher");
    // two octaves at the time 64 are 1.298 s, and the tone is 1600 Hz at their end
    begun(1u);
    control(65u, 127u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 64u);
    control(5u, 64u);
    note(84u, 127u);
    synth_played(&s_synth, s_out, 31150u);
    const embed_u32 middle = waves_played(480u);
    synth_played(&s_synth, s_out, 31200u);
    const embed_u32 end = waves_played(4800u);
    check_that((middle >= 7u) && (middle <= 9u) && (end >= 159u) && (end <= 161u),
               "a glide goes at an even speed for its time");
    // the same way from the key of the controller 84, with no pedal, and for one note alone
    begun(1u);
    control(5u, 64u);
    control(84u, 60u);
    note(84u, 127u);
    synth_played(&s_synth, s_out, 31150u);
    const embed_u32 halfway = waves_played(480u);
    synth_played(&s_synth, s_out, 31200u);
    const embed_u32 there = waves_played(4800u);
    synth_message(&s_synth, 0xb0u, 120u, 0u);
    synth_played(&s_synth, s_out, 9600u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 4800u);
    const embed_u32 alone = waves_played(4800u);
    check_that((halfway == middle) && (there == end) && (alone >= 39u) && (alone <= 41u),
               "a note glides from the key of the controller 84, and the note after it does not");
    // the voice of that key goes on with the new key, and the old key has no note any more
    begun(1u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 4800u);
    const embed_u64 notes = s_synth.canvas.notes;
    control(84u, 60u);
    note(72u, 50u);
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, 4800u);
    const embed_u32 moved = waves_played(4800u);
    check_that((s_synth.canvas.notes == notes) && (s_synth.canvas.partial[0].state == CANVAS_DOWN) &&
                   (s_synth.canvas.partial[0].key == 72u) && (s_synth.canvas.partial[0].velocity == 127u) &&
                   (s_synth.canvas.partial[1].state == CANVAS_FREE) && (moved >= 79u) && (moved <= 81u),
               "a note from a key that sounds moves the voice of that key");
    synth_message(&s_synth, 0x80u, 72u, 0u);
    check_that(s_synth.canvas.partial[0].state == CANVAS_RELEASED, "the new key ends that voice");
    // The offset in hertz: 120 steps of 0.1073 Hz are 12.9 Hz at each key, and one byte of the two does nothing. The
    // recording has 400 Hz at the key 60 and not 261.6 Hz, and thus the 12.9 Hz are 19.7 Hz of it
    begun(1u);
    static const embed_u8 s_up[11] = {0x41u, 0x10u, 0x42u, 0x12u, 0x40u, 0x11u, 0x17u, 0x0fu, 0x08u, 0x01u, 0xf7u};
    static const embed_u8 s_half[10] = {0x41u, 0x10u, 0x42u, 0x12u, 0x40u, 0x11u, 0x17u, 0x08u, 0x10u, 0xf7u};
    const int taken = synth_exclusive(&s_synth, s_up, EMBED_SIZEOF(s_up));
    const int half = synth_exclusive(&s_synth, s_half, EMBED_SIZEOF(s_half));
    note(60u, 127u);
    synth_played(&s_synth, s_out, 48000u);
    const embed_u32 low = waves_played(48000u);
    note(72u, 127u);
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, 48000u);
    const embed_u32 high = waves_played(48000u);
    check_that(taken && !half && (low >= 419u) && (low <= 421u) && (high >= 819u) && (high <= 821u),
               "the pitch offset is the same count of hertz for each key");
    // the filter of a tone with none of its own takes the top away and leaves the low part
    begun(1u);
    tone_control(0x20u, 14u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, 9600u);
    embed_i32 right = 0;
    for (embed_u32 at = 4800u; at < 9600u; at += 1u)
    {
        right = (s_out[(at * 2u) + 1u] > right) ? s_out[(at * 2u) + 1u] : right;
    }
    // 400 Hz over a cutoff of 200 Hz with the factor 1.12: 1 / sqrt(3^2 + 1.79^2) of the level
    check_that(near((double)right / middled(9000 * 256), 0.286, 0.01), "a cutoff goes a semitone down for each step");
}

static void pairs_checked(void)
{
    // the first zone is on the left side, and the second one is an octave up on the right side
    begun(7u);
    note(60u, 127u);
    const CanvasPartial *const partial = s_synth.canvas.partial;
    const int both = (partial[0].state == CANVAS_DOWN) && (partial[1].state == CANVAS_DOWN) &&
                     (partial[2].state == CANVAS_FREE) && (partial[0].begun == partial[1].begun);
    synth_played(&s_synth, s_out, 4800u);
    const embed_u32 left = waves_counted(4800u, 0u);
    const embed_u32 right = waves_counted(4800u, 1u);
    synth_message(&s_synth, 0x80u, 60u, 0u);
    synth_played(&s_synth, s_out, 9600u);
    check_that(both && (left >= 49u) && (left <= 51u) && (right >= 79u) && (right <= 81u) && !synth_sounds(&s_synth),
               "a note with two zones plays both of them on two partials");
    // the glide of one octave is the same for both partials
    begun(7u);
    control(65u, 127u);
    control(5u, 64u);
    note(60u, 127u);
    note(72u, 127u);
    check_that((s_synth.voice[2].glide != 0) && (s_synth.voice[2].glide == s_synth.voice[3].glide),
               "both partials of a note glide the same way");
    // the 13th note takes the partials of the first one
    begun(7u);
    for (embed_u32 key = 40u; key < 53u; key += 1u)
    {
        note(key, 100u);
    }
    embed_u32 first = 0u;
    embed_u32 last = 0u;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        first += ((partial[at].state != CANVAS_FREE) && (partial[at].key == 40u)) ? 1u : 0u;
        last += ((partial[at].state != CANVAS_FREE) && (partial[at].key == 52u)) ? 1u : 0u;
    }
    check_that((first == 0u) && (last == 2u), "12 notes of two partials play at once");
}

static void clicks_checked(void)
{
    begun(3u);
    embed_u32 at = 0u;
    for (embed_u32 key = 0u; key < 60u; key += 1u)
    {
        note(30u + key, 127u);
        synth_played(&s_synth, s_out + ((embed_u64)at * 2u), 333u);
        at += 333u;
    }
    embed_i32 step = 0;
    embed_i32 most = 0;
    for (embed_u32 frame = 1u; frame < at; frame += 1u)
    {
        const embed_i32 apart = s_out[frame * 2u] - s_out[(frame - 1u) * 2u];
        const embed_i32 size = (apart < 0) ? -apart : apart;
        step = (size > step) ? size : step;
        most = (s_out[frame * 2u] > most) ? s_out[frame * 2u] : most;
    }
    // one voice is 76000 at most, and it goes up over 240 frames
    check_that((most > 1000000) && (step < 4000), "notes that take the partials of others make no click");
}

static void lost_checked(void)
{
    begun(4u);
    note(60u, 100u);
    synth_played(&s_synth, s_out, 640u);
    check_that(silent(s_out, 0u, 640u) && !synth_sounds(&s_synth) && (s_synth.unread != EMBED_NULL) &&
                   (s_synth.unread_file == 4u),
               "a recording that does not read gives no sound, and the module names it");
    begun(90u);
    note(60u, 100u);
    synth_message(&s_synth, 0x99u, 36u, 100u);
    check_that((s_synth.absent[0][1] == (1ULL << 37u)) && (s_synth.absent[1][0] == (1ULL << 63u)) &&
                   (s_synth.absent[0][0] == 0ULL),
               "the module names a program and a drum set that the sounds do not have");
}

// a setting `value` of the patch at `place` of the part 1
static void patch(embed_u32 place, embed_u32 value)
{
    // each number is below 128
    const embed_u8 bytes[] = {0x41u,
                              0x10u,
                              0x42u,
                              0x12u,
                              0x40u,
                              0x01u,
                              (embed_u8)place,
                              (embed_u8)value,
                              (embed_u8)((0u - (0x41u + place + value)) & 0x7fu),
                              0xf7u};
    (void)synth_exclusive(&s_synth, bytes, EMBED_SIZEOF(bytes));
}

// the largest sample of `count` frames from the module
static embed_i32 peak_played(embed_u32 count)
{
    embed_i32 peak = 0;
    for (embed_u32 done = 0u; done < count; done += PLAY_FRAMES)
    {
        const embed_u32 run = ((count - done) < PLAY_FRAMES) ? (count - done) : PLAY_FRAMES;
        synth_played(&s_synth, s_out, run);
        for (embed_u32 at = 0u; at < (run * 2u); at += 1u)
        {
            const embed_i32 size = (s_out[at] < 0) ? -s_out[at] : s_out[at];
            peak = (size > peak) ? size : peak;
        }
    }
    return peak;
}

static void effects_checked(void)
{
    int sounds = 1;
    int falls = 1;
    int bounded = 1;
    for (embed_u32 macro = 0u; macro < 8u; macro += 1u)
    {
        begun(0u);
        patch(0x30u, macro);
        control(91u, 127u);
        note(60u, 127u);
        (void)peak_played(SOUND_FRAMES + 64u);
        sounds = sounds && (peak_played(24000u) > 20000);
        (void)peak_played(480000u);
        falls = falls && (peak_played(4800u) < 128);
        // the most of each setting, with all partials at the full level
        begun(1u);
        patch(0x30u, macro);
        patch(0x33u, 127u);
        patch(0x34u, 127u);
        patch(0x35u, 127u);
        patch(0x3bu, 127u);
        control(91u, 127u);
        control(93u, 127u);
        for (embed_u32 key = 0u; key < CANVAS_PARTIALS; key += 1u)
        {
            note(48u + key, 127u);
        }
        const embed_i32 peak = peak_played(480000u);
        bounded = bounded && (peak > 8388608) && (peak < 1000000000);
    }
    check_that(sounds, "each reverb goes on after the sound");
    check_that(falls, "each reverb comes to silence");
    check_that(bounded, "each reverb stays in range at the most of its settings");
    begun(0u);
    note(60u, 127u);
    synth_played(&s_synth, s_again, SOUND_FRAMES);
    begun(0u);
    control(93u, 127u);
    note(60u, 127u);
    synth_played(&s_synth, s_out, SOUND_FRAMES);
    embed_u32 other = 0u;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        const embed_i32 apart = s_out[at] - s_again[at];
        other += ((apart > 10000) || (apart < -10000)) ? 1u : 0u;
    }
    check_that(other > SOUND_FRAMES, "the chorus puts its sound beside that of the voice");
}

static embed_u32 rendered(const char *song, const char *sounds, const char *out)
{
    static char s_path[3][PATH_MAX_LEN];
    s_render = (MusicRender){
        .song = file_path(song, s_path[0]), .sounds = file_path(sounds, s_path[1]), .out = file_path(out, s_path[2])};
    return music_rendered(&s_render);
}

// a multiple of the length of each call below
#define RING_FRAMES 7680u

// the sound of a chord with a tail, whose voices `workers` threads play, in calls of `run` frames
static void chord_played(embed_u32 workers, embed_u32 run, embed_i32 *out)
{
    begun(0u);
    s_synth.workers = workers;
    control(91u, 90u);
    for (embed_u32 key = 40u; key < 76u; key += 3u)
    {
        note(key, 100u);
    }
    for (embed_u32 done = 0u; done < RING_FRAMES; done += run)
    {
        if (done == (run * 2u))
        {
            // more notes than partials, and thus some voices go to their tails
            for (embed_u32 key = 41u; key < 90u; key += 2u)
            {
                note(key, 90u);
            }
        }
        synth_played(&s_synth, out + (done * 2u), run);
    }
}

static void rings_checked(void)
{
    static embed_i32 s_here[RING_FRAMES * 2u];
    static embed_i32 s_shared[RING_FRAMES * 2u];
    static const embed_u32 s_runs[] = {64u, 120u, 960u};
    int right = 1;
    for (embed_u32 at = 0u; at < 3u; at += 1u)
    {
        chord_played(0u, s_runs[at], s_here);
        chord_played(4u, s_runs[at], s_shared);
        right = right && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_here, .other = s_shared,
                                     .bytes = EMBED_SIZEOF(s_here)) == 0);
    }
    embed_i32 loud = 0;
    for (embed_u32 at = 0u; at < (RING_FRAMES * 2u); at += 1u)
    {
        loud |= s_shared[at];
    }
    check_that(right && (loud != 0), "the voices on the ring give the samples of the voices on one thread");

    // a set of its own, whose recordings no note read yet
    static ToneSet s_new;
    embed_u32 line = 0u;
    char path[PATH_MAX_LEN];
    right = tones_read(&s_new, file_path("set.txt", path), s_refused, &line) == TONES_READ;
    synth_begun(&s_synth, &s_new);
    s_synth.live = 1u;
    note(60u, 100u);
    // the recording comes while the module plays, and the note then begins at its start
    embed_i32 first = 0;
    for (embed_u32 waited = 0u; right && (waited < 1000u) && (first == 0); waited += 1u)
    {
        synth_played(&s_synth, s_shared, 64u);
        for (embed_u32 at = 0u; at < 128u; at += 1u)
        {
            first |= s_shared[at];
        }
        platform_paused((first == 0) ? 1u : 0u);
    }
    synth_begun(&s_synth, &s_new);
    note(60u, 100u);
    synth_played(&s_synth, s_here, 64u);
    check_that(right && (first != 0) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_here, .other = s_shared, .bytes = 512u) == 0),
               "a live note waits for its recording without the module, and then it plays from its start");
    // the end of the set waits for a read that a note asked for
    tones_ended(&s_new);
    (void)tones_read(&s_new, file_path("set.txt", path), s_refused, &line);
    synth_begun(&s_synth, &s_new);
    s_synth.live = 1u;
    note(60u, 100u);
    tones_ended(&s_new);
    synth_begun(&s_synth, &s_set);
}

static void render_checked(void)
{
    static const embed_u8 s_song[] = {0u,  0xb0u, 7u,  127u, 0u,    91u,   0u,  0u, 0xffu, 0x21u, 1u,    0u,
                                      10u, 0x90u, 60u, 127u, 0x81u, 0x40u, 60u, 0u, 0u,    0xffu, 0x2fu, 0u};
    song_file("one.mid", s_song, EMBED_SIZEOF(s_song));
    check_that(rendered("one.mid", "set.txt", "one.wav") == PROJECT_READ, "a song goes into a WAV file");
    const embed_u64 size = wave_read("one.wav");
    static const embed_u8 s_head[] = {0x57u, 0x41u, 0x56u, 0x45u, 0x66u, 0x6du, 0x74u, 0x20u, 16u,   0u,   0u,
                                      0u,    1u,    0u,    2u,    0u,    0x80u, 0xbbu, 0u,    0u,    0u,   0x65u,
                                      4u,    0u,    6u,    0u,    24u,   0u,    0x64u, 0x61u, 0x74u, 0x61u};
    const embed_u64 bytes = s_render.frames * 6ULL;
    check_that((size == (44ULL + bytes)) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_wave + 8, .other = s_head, .bytes = 32u) == 0) &&
                   ((s_wave[40] | ((embed_u64)s_wave[41] << 8u) | ((embed_u64)s_wave[42] << 16u)) == bytes) &&
                   ((s_wave[4] | ((embed_u64)s_wave[5] << 8u) | ((embed_u64)s_wave[6] << 16u)) == (bytes + 36ULL)),
               "the head of the file has the format and the bytes of the sound");
    int right = size > (44ULL + (3500ULL * 6ULL));
    for (embed_u32 at = 0u; right && (at < 3500u); at += 1u)
    {
        // the tick 10 of 960 in a second is the frame 500
        const embed_i32 wanted = (at < 500u) ? 0 : middled(sound_at(at - 500u, 0u));
        right = wave_sample((embed_u64)at * 2u) == wanted;
    }
    check_that(right, "the first note is at its exact frame, and a quiet song keeps each sample");
    const embed_u64 first = s_render.frames;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_out, .src = s_wave, .bytes = 60000u);
    (void)rendered("one.mid", "set.txt", "again.wav");
    check_that((wave_read("again.wav") == size) && (s_render.frames == first) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_out, .other = s_wave, .bytes = 60000u) == 0),
               "the same song gives the same bytes");
}

static void loud_checked(void)
{
    static const embed_u8 s_loud[] = {0u,   0xb0u, 7u,   127u,  0u,    0xc0u, 1u,  0u,    0x90u, 60u,   127u,
                                      0u,   60u,   127u, 0u,    60u,   127u,  0u,  60u,   127u,  0u,    60u,
                                      127u, 0u,    60u,  127u,  0x83u, 0x60u, 60u, 0u,    0u,    0xffu, 0x21u,
                                      1u,   1u,    0u,   0x90u, 60u,   9u,    0u,  0xffu, 0x2fu, 0u};
    song_file("loud.mid", s_loud, EMBED_SIZEOF(s_loud));
    const embed_u32 answer = rendered("loud.mid", "set.txt", "loud.wav");
    const embed_u64 values = (wave_read("loud.wav") - 44ULL) / 3ULL;
    embed_i32 most = 0;
    for (embed_u64 at = 0ULL; (answer == PROJECT_READ) && (at < values); at += 1ULL)
    {
        const embed_i32 value = wave_sample(at);
        most = (value > most) ? value : ((-value > most) ? -value : most);
    }
    check_that((s_render.peak > 0x7fffffu) && (most == 8103830), "a song past the top comes down as a whole");
    check_that(s_render.other_port == 1u, "the render counts the events of another port");
}

static void render_refused(void)
{
    static const embed_u8 s_absent[] = {0u, 0xc0u, 4u, 0u, 0x90u, 60u, 127u, 0u, 0xffu, 0x2fu, 0u};
    song_file("absent.mid", s_absent, EMBED_SIZEOF(s_absent));
    text_file("no.mid", "this is no song");
    text_file("no.txt", "sounds 1\ntone 1 0 plain.sfz\nnoise\n");
    check_that((rendered("none.mid", "set.txt", "x.wav") == PROJECT_UNREAD) &&
                   (rendered("no.mid", "set.txt", "x.wav") == PROJECT_SONG) &&
                   (rendered("one.mid", "no.txt", "x.wav") == PROJECT_SOUNDS) && (s_render.line == 3u) &&
                   (rendered("one.mid", "set.txt", "no folder/x.wav") == RENDER_UNWRITTEN),
               "a render that does not go on says where it stopped");
    char path[PATH_MAX_LEN];
    check_that((rendered("absent.mid", "set.txt", "x.wav") == PROJECT_RECORDING) &&
                   (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_render.refused,
                               .other = file_path("none.flac", path), .cap = TONE_PATH_BYTES) != 0),
               "a recording that does not read gives its path");
    check_that(wave_read("x.wav") == 0ULL, "a render that did not go on leaves no file");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("synth", s_folder);
    tables_checked();
    sounds_made();
    pitch_checked();
    turns_checked();
    levels_checked();
    loops_checked();
    moves_checked();
    controls_checked();
    pairs_checked();
    clicks_checked();
    lost_checked();
    effects_checked();
    rings_checked();
    tones_ended(&s_set);
    render_checked();
    loud_checked();
    render_refused();
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// synth_voice.c: the sound of one voice (synth.h). The controllers give a pitch, a cutoff and a level for each block.
// The level goes in a straight line from that of the block before.
//
// The curves are those of the machine. The level goes with the square of the velocity, of the volume and of the
// expression, and the last two have 127 steps together. The manual gives the ranges of the routes. The envelope, the
// filter, the vibrato and the glide follow measurements (control_tables.h)
#include "synth.h"

#include "control_tables.h"
#include "voice_tables.h"

// the cents of 1/100 dB of a level with 8 bits after the point, in 1/1000. A dB is 1200 / 6.0206 cents
#define CENTIBEL_CENTS 510250
// The cents that an envelope falls in its whole time, near 96 dB. The release of a zone is the time of 72 dB, and thus
// its whole time is 4 / 3 of that
#define FALL_WHOLE (19200LL * SYNTH_CENT)
// the frames of the fade of a voice that stops at once, and the frames of 1 ms
#define FADE_FRAMES 576u
#define MS_FRAMES 48u
// the least release, in ms, so that the end of a note makes no click
#define RELEASE_LEAST 4u
// The pitch offset: its middle, its most steps, and a step in 1/10000 Hz. From the pitch of the last number on, in Hz,
// it is a part of the pitch
#define OFFSET_MIDDLE 128
#define OFFSET_MOST 120
#define OFFSET_STEP 1073
#define OFFSET_TOP 1560
// the cents of a step of the cutoff, and the last cutoff of the table
#define CUTOFF_STEP (100 * SYNTH_CENT)
#define CUTOFF_LAST (12600 * SYNTH_CENT)
// The first resonance of the table of the dampings. A recording with a cutoff of its own is flat at the resonance 64,
// and the table has that damping near 50
#define RESONANCE_FIRST 32
#define RESONANCE_FLAT 14
// The steps of the wave of the vibrato in a frame for 1 Hz. Then the step of its speed for a tone with no change, and
// the last step of 0.1 Hz. A vibrato of the tone comes in over VIBRATO_FADE frames
#define WAVE_HERTZ 89478u
#define VIBRATO_STEP 60
#define VIBRATO_EVEN 96
#define VIBRATO_FADE 14400
// the greatest step of the level, and the level that it has in 1/100 of a step
#define LEVEL_STEPS 127
#define LEVEL_TOP 12797

// what the controllers of a part give for one block
typedef struct
{
    embed_i64 pitch;
    embed_i64 cutoff;
    embed_i64 level;
    embed_i64 speed;
    embed_i64 wave_pitch;
    embed_i64 wave_cutoff;
    embed_i64 wave_level;
} VoiceRoute;

static const embed_u8 *part_page(const Synth *synth, const SynthVoice *voice)
{
    return synth->canvas.map[CANVAS_PAGE_PART + voice->part];
}

// the value `value` of a source, 1 at 8192, through its row `row` of the routes, onto `route`
static void source_put(VoiceRoute *route, const embed_u8 *row, embed_i64 value)
{
    // the ranges of the manual: 24 semitones, 9600 cents, all of the level, 10 Hz, 600 and 2400 cents, all of the level
    route->pitch += ((embed_i64)row[0] - 64) * 100 * SYNTH_CENT * value / 8192;
    route->cutoff += ((embed_i64)row[1] - 64) * 150 * SYNTH_CENT * value / 8192;
    route->level += ((embed_i64)row[2] - 64) * (1LL << SYNTH_ONE_BITS) / 64 * value / 8192;
    route->speed += ((embed_i64)row[3] - 64) * 1000 / 64 * value / 8192;
    route->wave_pitch += (embed_i64)row[4] * 600 * SYNTH_CENT / 127 * value / 8192;
    route->wave_cutoff += (embed_i64)row[5] * 2400 * SYNTH_CENT / 127 * value / 8192;
    route->wave_level += (embed_i64)row[6] * (1LL << SYNTH_ONE_BITS) / 127 * value / 8192;
}

// each source of the part of `voice` through the routes
static VoiceRoute routed(const Synth *synth, const SynthVoice *voice)
{
    const embed_u8 *const rows = synth->canvas.map[CANVAS_PAGE_ROUTE + voice->part];
    const CanvasPart *const part = &synth->canvas.part[voice->part];
    VoiceRoute route = {.level = 1LL << SYNTH_ONE_BITS, .speed = 0};
    source_put(&route, rows + CANVAS_ROUTE_MODULATION, (embed_i64)part->modulation * 8192 / 127);
    source_put(&route, rows + CANVAS_ROUTE_BEND, (embed_i64)part->bend - 8192);
    source_put(&route, rows + CANVAS_ROUTE_PRESSURE, (embed_i64)part->pressure * 8192 / 127);
    source_put(&route, rows + CANVAS_ROUTE_KEY_PRESSURE, (embed_i64)part->key_pressure[voice->key] * 8192 / 127);
    source_put(&route, rows + CANVAS_ROUTE_FREE_ONE, (embed_i64)part->free_one * 8192 / 127);
    source_put(&route, rows + CANVAS_ROUTE_FREE_TWO, (embed_i64)part->free_two * 8192 / 127);
    return route;
}

// The page `page` of the drum map of `voice` at its key
static embed_u32 drum_setting(const Synth *synth, const SynthVoice *voice, embed_u32 page)
{
    const embed_u32 map = part_page(synth, voice)[CANVAS_RHYTHM];
    // a part that stopped its drums since the note began takes the first map
    const embed_u32 pages = CANVAS_PAGE_DRUM + (((map == 2u) ? 1u : 0u) * CANVAS_DRUM_PAGES);
    return synth->canvas.map[pages + page][voice->key];
}

// The time `ms` in frames, with the change `change` of the tone, 64 for none. The change moves the place in `table`, up
// to the place `top` or the place of the time itself
static embed_u64 time_frames(const embed_u32 *table, embed_u32 ms, embed_u32 change, embed_u32 top)
{
    if (change == 64u)
    {
        return (embed_u64)ms * MS_FRAMES;
    }
    embed_u32 step = 0u;
    for (embed_u32 half = CONTROL_TIMES / 2u; half != 0u; half /= 2u)
    {
        step += (table[step + half] <= ms) ? half : 0u;
    }
    // a time past the table takes its last place. The places have 8 bits after the point
    const embed_u64 wide = (step < (CONTROL_TIMES - 1u)) ? (table[step + 1u] - table[step]) : 1ULL;
    const embed_u64 inside = (step < (CONTROL_TIMES - 1u)) ? (((embed_u64)(ms - table[step]) * 256ULL) / wide) : 0ULL;
    const embed_i64 own = (embed_i64)(((embed_u64)step * 256ULL) + inside);
    const embed_i64 moved = own + (((embed_i64)change - 64) * 256);
    const embed_i64 last = ((embed_i64)CONTROL_TIMES - 1) * 256;
    const embed_i64 most = (own > ((embed_i64)top * 256)) ? own : ((embed_i64)top * 256);
    const embed_i64 place = (moved < 0) ? 0 : ((moved > most) ? most : moved);
    const embed_i64 from = table[place >> 8];
    const embed_i64 to = table[(place < last) ? ((place >> 8) + 1) : (place >> 8)];
    // both times are above 0, and the second is not below the first
    return (embed_u64)(((from * 256) + ((to - from) * (place & 0xff))) * (embed_i64)MS_FRAMES / 256);
}

// the wait of the vibrato in frames for the change `change` of its delay
static embed_i64 vibrato_wait(embed_u32 change)
{
    const embed_i64 way = (change > 64u) ? ((embed_i64)change - 64) : 0;
    embed_u32 step = 0u;
    while ((step < (CONTROL_DELAYS - 2u)) && (way >= (embed_i64)s_delay_steps[step + 1u]))
    {
        step += 1u;
    }
    const embed_i64 from = s_delays[step];
    const embed_i64 wide = (embed_i64)s_delay_steps[step + 1u] - s_delay_steps[step];
    return (from + (((embed_i64)s_delays[step + 1u] - from) * (way - s_delay_steps[step]) / wide)) * MS_FRAMES;
}

// The speed of the vibrato in 1/100 Hz for the change `change` of its rate. A step is 0.1 Hz, and 0.35 Hz near the top
static embed_i64 vibrato_speed(embed_u32 change)
{
    const embed_i64 step = VIBRATO_STEP + (embed_i64)change - 64;
    const embed_i64 high = 1004 + ((step - VIBRATO_EVEN - 1) * 35);
    return (step > VIBRATO_EVEN) ? high : ((step > 0) ? (step * 10) : 0);
}

// The pitch of `voice` in cents above that of its recording
static embed_i64 pitch_of(const Synth *synth, const SynthVoice *voice, const VoiceRoute *route, embed_i64 wave)
{
    const embed_u8 *const page = part_page(synth, voice);
    const embed_u8 *const system = synth->canvas.map[CANVAS_PAGE_SYSTEM];
    const CanvasPart *const part = &synth->canvas.part[voice->part];
    const embed_i64 tune = ((embed_i64)system[1] << 8) + ((embed_i64)system[2] << 4) + system[3] - 1024;
    // the master tune is in 1/10 cent, and the fine tune goes to 100 cents each way
    embed_i64 cents = (tune * SYNTH_CENT / 10) + (((embed_i64)part->fine - 8192) * 100 * SYNTH_CENT / 8192);
    // the numbers of a zone are far inside 64 bits
    cents += (((embed_i64)voice->key - voice->zone->root) * 100 + voice->zone->tune) * SYNTH_CENT;
    if (voice->drums != 0u)
    {
        cents += ((embed_i64)drum_setting(synth, voice, CANVAS_DRUM_PITCH) - 64) * 100 * SYNTH_CENT;
    }
    else
    {
        cents +=
            ((embed_i64)page[CANVAS_KEY_SHIFT] + system[CANVAS_MASTER_KEY] + part->coarse - 192) * 100 * SYNTH_CENT;
        cents += ((embed_i64)page[CANVAS_SCALE + (voice->key % 12u)] - 64) * SYNTH_CENT;
    }
    // a step of the depth of the vibrato is 2 cents, for a tone with no vibrato of its own too
    const embed_i64 own =
        (page[CANVAS_VIBRATO_DEPTH] > 64u) ? (((embed_i64)page[CANVAS_VIBRATO_DEPTH] - 64) * 2 * SYNTH_CENT) : 0;
    // the frames of a voice are far inside 63 bits
    const embed_i64 since = (embed_i64)voice->sound_for - vibrato_wait(page[CANVAS_VIBRATO_DELAY]);
    const embed_i64 come = (since < 0) ? 0 : ((since > VIBRATO_FADE) ? VIBRATO_FADE : since);
    const embed_i64 depth = route->wave_pitch + (own * come / VIBRATO_FADE);
    return cents + route->pitch + voice->glide + (depth * wave / 32768);
}

// The ratio `ratio` of `voice` with the pitch offset of its part, which is a count of hertz. A step is 0.1073 Hz by the
// measure, and the offset stays between 120 steps down and up. From 1560 Hz on it is a part of the pitch. A drum counts
// as the key 60 with the tune of the drum
static embed_i64 offset_taken(const Synth *synth, const SynthVoice *voice, embed_i64 ratio)
{
    const embed_u8 *const page = part_page(synth, voice);
    const embed_i64 value = ((embed_i64)page[CANVAS_PITCH_OFFSET] * 16) + page[CANVAS_PITCH_OFFSET_LOW] - OFFSET_MIDDLE;
    const embed_i64 steps = (value < -OFFSET_MOST) ? -OFFSET_MOST : ((value > OFFSET_MOST) ? OFFSET_MOST : value);
    if (steps == 0)
    {
        return ratio;
    }
    const embed_i64 root =
        (voice->drums != 0u) ? -900 : ((((embed_i64)voice->zone->root - 69) * 100) - voice->zone->tune);
    // the ratio that plays the recording at 440 Hz, which has the same hertz for each key
    const embed_i64 even = synth_ratio(-root * SYNTH_CENT);
    const embed_i64 high = ratio * 440 / OFFSET_TOP;
    const embed_i64 moved = ratio + (steps * OFFSET_STEP * ((even > high) ? even : high) / (440LL * 10000LL));
    // the lowest keys have fewer hertz than the offset takes away, and a recording does not go back
    return (moved > (ratio >> 6u)) ? moved : (ratio >> 6u);
}

// The level of `voice` with no envelope and no pan, with SYNTH_ONE_BITS after the point
static embed_i64 level_of(const Synth *synth, const SynthVoice *voice, const VoiceRoute *route, embed_i64 wave)
{
    const embed_u8 *const page = part_page(synth, voice);
    const CanvasPart *const part = &synth->canvas.part[voice->part];
    embed_i64 velocity = ((embed_i64)voice->velocity * page[CANVAS_VELOCITY_DEPTH] / 64) +
                         (((embed_i64)page[CANVAS_VELOCITY_OFFSET] - 64) * 2);
    velocity = (velocity < 1) ? 1 : ((velocity > 127) ? 127 : velocity);
    const embed_i64 master = synth->canvas.map[CANVAS_PAGE_SYSTEM][CANVAS_MASTER_VOLUME];
    // The three values have 21 bits, and 127^3 is the most of them. Their square goes down to a whole step, and thus a
    // volume of 10 or less is silent
    const embed_i64 values = (embed_i64)page[CANVAS_VOLUME] * part->expression * master;
    const embed_i64 most = 127LL * 127LL * 127LL;
    const embed_i64 steps = (values * values * LEVEL_TOP) / (100 * most * most);
    embed_i64 level = (velocity << SYNTH_ONE_BITS) / 127;
    if (voice->drums != 0u)
    {
        level = level * drum_setting(synth, voice, CANVAS_DRUM_LEVEL) / 127;
    }
    level = ((level * level) >> SYNTH_ONE_BITS) * steps / LEVEL_STEPS;
    level = (level * synth_ratio((embed_i64)voice->volume * CENTIBEL_CENTS / 1000)) >> SYNTH_ONE_BITS;
    // a wave of the level goes down from the level and back
    const embed_i64 down = (route->wave_level * (32768 - wave)) >> 16;
    const embed_i64 routes = route->level - down;
    level = (routes > 0) ? ((level * routes) >> SYNTH_ONE_BITS) : 0;
    // the soft pedal takes up to 3 dB
    return level - (level * part->soft * 3 / 1270);
}

// The next `count` frames of the envelope of `voice`, whose attack has `attack` frames. The answer is its level at
// their end, or -1 for a voice at its end
static embed_i64 envelope_stepped(const Synth *synth, SynthVoice *voice, embed_u32 count, int fades, embed_u64 attack)
{
    const embed_u8 *const page = part_page(synth, voice);
    const ToneZone *const zone = voice->zone;
    const embed_u64 hold = attack + ((embed_u64)zone->hold * MS_FRAMES);
    voice->sound_for += count;
    const int released = (voice->released != 0u) && (zone->loop != TONE_LOOP_SHOT);
    // a note that ends in its attack falls from the level that it has, and does not go on up
    voice->risen += (released || fades) ? 0u : count;
    if (fades)
    {
        voice->fall += FALL_WHOLE * count / FADE_FRAMES;
    }
    else if (released)
    {
        const embed_u32 ms = (zone->release > RELEASE_LEAST) ? zone->release : RELEASE_LEAST;
        const embed_u64 frames = time_frames(s_releases, ms * 4u / 3u, page[CANVAS_RELEASE], CONTROL_RELEASE_TOP);
        // the least time is that of RELEASE_LEAST, and the count of the frames fits 63 bits
        voice->fall += FALL_WHOLE * count / (embed_i64)((frames > 256ULL) ? frames : 256ULL);
    }
    else if ((voice->sound_for > hold) && (zone->sustain < 1000u))
    {
        // a sustain of 0 goes down for all of the decay
        const embed_u64 frames = time_frames(s_releases, zone->decay, page[CANVAS_DECAY], CONTROL_TIMES - 1u) + 1ULL;
        embed_i64 most = 0;
        while ((most < FALL_WHOLE) && (synth_ratio(-most) > ((embed_i64)zone->sustain << SYNTH_ONE_BITS) / 1000))
        {
            most += 25 * SYNTH_CENT;
        }
        const embed_i64 fall = voice->fall + (FALL_WHOLE * count / (embed_i64)frames);
        voice->fall = (fall < most) ? fall : most;
    }
    if (voice->fall >= FALL_WHOLE)
    {
        return -1;
    }
    const embed_i64 level = synth_ratio(-voice->fall);
    // the place inside the attack is below its frames, and the level has SYNTH_ONE_BITS
    return (voice->risen < attack) ? (level * (embed_i64)voice->risen / (embed_i64)attack) : level;
}

// the gain of a side for the pan `pan`, from 0 to 127
static embed_i64 pan_gain(embed_i64 pan, embed_u32 side)
{
    // the pan is not below 0
    const embed_u32 step = (embed_u32)pan >> 3u;
    // the first step is from 1 to 8, as the pan 1 is the left side alone, and the last one is from 120 to 127
    const embed_i64 first = ((step == 0u) && (pan > 0)) ? 1 : 0;
    const embed_i64 inside = (pan & 7) - first;
    const embed_i64 width = ((step == 0u) || (step == 15u)) ? 7 : 8;
    const embed_i64 from = s_pans[(side == 0u) ? step : (16u - step)];
    const embed_i64 to = s_pans[(side == 0u) ? (step + 1u) : (15u - step)];
    return from + ((to - from) * inside / width);
}

// The gains of `voice` for each bus and each side at the end of a block, for its level `level`
static void gains_made(const Synth *synth, const SynthVoice *voice, embed_i64 level,
                       embed_i64 gain[SYNTH_BUSES][SYNTH_SIDES])
{
    const embed_u8 *const page = part_page(synth, voice);
    const embed_i64 master = (embed_i64)synth->canvas.map[CANVAS_PAGE_SYSTEM][CANVAS_MASTER_PAN] - 64;
    embed_i64 pan = (page[CANVAS_PAN] != 0u) ? page[CANVAS_PAN] : voice->pan;
    embed_i64 reverb = page[CANVAS_REVERB_SEND];
    embed_i64 chorus = page[CANVAS_CHORUS_SEND];
    if (voice->drums != 0u)
    {
        const embed_u32 own = drum_setting(synth, voice, CANVAS_DRUM_PAN);
        pan += ((own != 0u) ? (embed_i64)own : voice->pan) - 64;
        reverb = reverb * drum_setting(synth, voice, CANVAS_DRUM_REVERB) / 127;
        chorus = chorus * drum_setting(synth, voice, CANVAS_DRUM_CHORUS) / 127;
    }
    pan += master + ((embed_i64)voice->zone->pan * 64 / 100);
    pan = (pan < 0) ? 0 : ((pan > 127) ? 127 : pan);
    for (embed_u32 side = 0u; side < SYNTH_SIDES; side += 1u)
    {
        gain[SYNTH_BUS_OUT][side] = (level * pan_gain(pan, side)) >> 15u;
        // the sound goes to the effects ahead of its pan, as in the machine
        gain[SYNTH_BUS_REVERB][side] = level * reverb / 127;
        gain[SYNTH_BUS_CHORUS][side] = level * chorus / 127;
    }
}

// The sample of the channel `channel` at the frame `frame` of the recording of `voice`, which can be outside of it. A
// loop goes on past its end, and the frames before its start are those of its end once it went round
static embed_i64 frame_at(const SynthVoice *voice, embed_i64 frame, embed_u32 channel, int loops)
{
    const ToneSample *const sample = voice->sample;
    const embed_i64 start = voice->zone->loop_start;
    const embed_i64 length = (embed_i64)voice->zone->loop_end + 1 - start;
    embed_i64 at = frame;
    if (loops)
    {
        at = (at >= (start + length)) ? (start + ((at - start) % length)) : at;
        at = ((voice->looped != 0u) && (at < start)) ? (at + length) : at;
    }
    return ((at >= 0) && (at < (embed_i64)sample->count)) ? sample->frames[((embed_u64)at * sample->channels) + channel]
                                                          : 0;
}

// whether the recording of `voice` goes round now
static int voice_loops(const SynthVoice *voice)
{
    const ToneZone *const zone = voice->zone;
    const int on = (zone->loop == TONE_LOOP_ON) || ((zone->loop == TONE_LOOP_KEY) && (voice->released == 0u));
    return on && (zone->loop_end > zone->loop_start) && (zone->loop_end < voice->sample->count);
}

// The samples of each side of the recording of `voice` at the place `place`, through the weights of its share of a
// frame. The frames around the ends of the loop go on at its other end where `loops` is 1
static void sample_taken(const SynthVoice *voice, embed_u64 place, int loops, embed_i64 *side)
{
    const ToneSample *const sample = voice->sample;
    // the first weight goes to 7 frames before the place
    const embed_i64 first = (embed_i64)(place >> 32u) - ((embed_i64)(VOICE_TAPS / 2u) - 1);
    const embed_u32 share = (embed_u32)place;
    const embed_u32 row = share >> 24u;
    // 15 bits of the share between two rows
    const embed_i32 inside = (embed_i32)((share >> 9u) & 0x7fffu);
    embed_i32 weight[VOICE_TAPS];
    for (embed_u32 tap = 0u; tap < VOICE_TAPS; tap += 1u)
    {
        const embed_i32 from = s_taps[row][tap];
        weight[tap] = (from * 32768) + ((s_taps[row + 1u][tap] - from) * inside);
    }
    const embed_i64 end = (embed_i64)(loops ? (voice->zone->loop_end + 1u) : sample->count);
    const int apart = (first < 0) || ((first + VOICE_TAPS) > end) ||
                      (loops && (voice->looped != 0u) && (first < (embed_i64)voice->zone->loop_start));
    for (embed_u32 channel = 0u; channel < sample->channels; channel += 1u)
    {
        embed_i64 sum = 0;
        if (apart)
        {
            for (embed_u32 tap = 0u; tap < VOICE_TAPS; tap += 1u)
            {
                sum += frame_at(voice, first + tap, channel, loops) * weight[tap];
            }
        }
        else
        {
            const embed_i32 *const from = sample->frames + ((embed_u64)first * sample->channels) + channel;
            for (embed_u32 tap = 0u; tap < VOICE_TAPS; tap += 1u)
            {
                sum += (embed_i64)from[(embed_u64)tap * sample->channels] * weight[tap];
            }
        }
        // the weights have the sum 2^29
        side[channel] = (sum + (1LL << 28)) >> 29;
    }
    side[1] = (sample->channels == 1u) ? side[0] : side[1];
}

// The frames of the crossfade of the loop of `voice`. It is not longer than the loop or than the sound ahead of it
static embed_u64 loop_fade(const SynthVoice *voice)
{
    const ToneZone *const zone = voice->zone;
    const embed_u64 length = ((embed_u64)zone->loop_end + 1ULL) - zone->loop_start;
    const embed_u64 most = (length < zone->loop_start) ? length : zone->loop_start;
    const embed_u64 frames = (embed_u64)zone->crossfade * voice->sample->rate / 1000ULL;
    return (frames < most) ? frames : most;
}

// The samples of `voice` in a loop with a crossfade of `fade` frames that begins at the place `from`. The sound of one
// loop before comes in, and thus the end of the loop is the sound ahead of its start
static void fade_taken(const SynthVoice *voice, embed_u64 from, embed_u64 fade, embed_u64 length, embed_i64 *side)
{
    sample_taken(voice, voice->at, 0, side);
    if (voice->at < from)
    {
        return;
    }
    embed_i64 before[SYNTH_SIDES];
    sample_taken(voice, voice->at - length, 0, before);
    // the share of the sound before has 15 bits
    const embed_i64 share = (embed_i64)(((voice->at - from) >> 17u) / fade);
    for (embed_u32 one = 0u; one < SYNTH_SIDES; one += 1u)
    {
        side[one] += (before[one] - side[one]) * share / 32768;
    }
}

// The cutoff of a recording with no filter of its own that goes `down` below its open place
static embed_i64 open_cutoff(embed_i64 down)
{
    const embed_i64 step = down / CUTOFF_STEP;
    const embed_i64 last = (embed_i64)CONTROL_OPENS - 1;
    if (step >= last)
    {
        return ((embed_i64)s_opens[last] * SYNTH_CENT) - (down - (last * CUTOFF_STEP));
    }
    const embed_i64 from = s_opens[step];
    return (from * SYNTH_CENT) + (((embed_i64)s_opens[step + 1] - from) * (down % CUTOFF_STEP) / 100);
}

// the damping of a filter for the resonance `resonance`, with SYNTH_ONE_BITS
static embed_i64 damping_of(embed_i64 resonance)
{
    const embed_i64 last = ((embed_i64)CONTROL_DAMPINGS - 1) * 4;
    const embed_i64 way = resonance - RESONANCE_FIRST;
    const embed_i64 place = (way < 0) ? 0 : ((way > last) ? last : way);
    const embed_i64 from = s_dampings[place / 4];
    const embed_i64 to = s_dampings[(place < last) ? ((place / 4) + 1) : (place / 4)];
    return ((from * 4) + ((to - from) * (place % 4))) << (SYNTH_ONE_BITS - 12u);
}

// The three numbers of a filter with the cutoff `cutoff` and the resonance `resonance`, with SYNTH_ONE_BITS
static void filter_made(embed_i64 cutoff, embed_i64 resonance, embed_i64 *factor)
{
    const embed_i64 place = (cutoff < 0) ? 0 : ((cutoff > CUTOFF_LAST) ? CUTOFF_LAST : cutoff);
    // the last place of the table has no place after it
    const embed_i64 step = place / (100 * SYNTH_CENT);
    const embed_i64 from = s_cutoffs[step];
    const embed_i64 to = s_cutoffs[(step < (embed_i64)(VOICE_CUTOFFS - 1u)) ? (step + 1) : step];
    const embed_i64 tangent = from + ((to - from) * (place % (100 * SYNTH_CENT)) / (100 * SYNTH_CENT));
    const embed_i64 one = 1LL << SYNTH_ONE_BITS;
    const embed_i64 sum = one + ((tangent * (tangent + damping_of(resonance))) >> SYNTH_ONE_BITS);
    factor[0] = (one << SYNTH_ONE_BITS) / sum;
    factor[1] = (tangent * factor[0]) >> SYNTH_ONE_BITS;
    factor[2] = (tangent * factor[1]) >> SYNTH_ONE_BITS;
}

// `value` through the filter `factor`, whose values of this side are at `kept`. They have 6 bits after the point
static embed_i64 filtered(const embed_i64 *factor, embed_i64 *kept, embed_i64 value)
{
    const embed_i64 apart = (value * 64) - kept[1];
    const embed_i64 band = ((factor[0] * kept[0]) + (factor[1] * apart)) >> SYNTH_ONE_BITS;
    const embed_i64 low = kept[1] + (((factor[1] * kept[0]) + (factor[2] * apart)) >> SYNTH_ONE_BITS);
    kept[0] = (2 * band) - kept[0];
    kept[1] = (2 * low) - kept[1];
    return low >> 6;
}

// The glide of `voice` `count` frames nearer to its key. Its speed is even, and a glide of the time 0 is there at once
static void glide_stepped(const Synth *synth, SynthVoice *voice, embed_u32 count)
{
    if (voice->glide == 0)
    {
        return;
    }
    const embed_u32 time = synth->canvas.part[voice->part].portamento_time;
    // the last 16 steps of the time are parts of one slow speed, 96 s for an octave
    const embed_u32 last = (CONTROL_GLIDES - 1u) * 8u;
    const embed_i64 from = s_glides[(time < last) ? (time / 8u) : 0u];
    const embed_i64 to = s_glides[(time < last) ? ((time / 8u) + 1u) : 0u];
    const embed_i64 octave =
        (time < last) ? (from + ((to - from) * (embed_i64)(time % 8u) / 8)) : (96000 / (128 - (embed_i64)time));
    // a step of less than 1/256 of a cent goes up to it, so that the glide ends
    const embed_i64 even =
        (octave > 0) ? (1200LL * SYNTH_CENT * count / (octave * (embed_i64)MS_FRAMES)) : 0x7fffffffLL;
    const embed_i64 step = (even > 0) ? even : 1;
    const embed_i64 left = (voice->glide > 0) ? voice->glide : -(embed_i64)voice->glide;
    const embed_i64 now = (left > step) ? (left - step) : 0;
    // the way is no longer than it was
    voice->glide = (embed_i32)((voice->glide > 0) ? now : -now);
}

int synth_voice_played(Synth *synth, SynthVoice *voice, embed_u32 count, int fades)
{
    const embed_u8 *const page = part_page(synth, voice);
    const int first = voice->sound_for == 0ULL;
    const VoiceRoute route = routed(synth, voice);
    const embed_i64 wave = synth_sine(voice->wave);
    const embed_i64 moved_speed = vibrato_speed(page[CANVAS_VIBRATO_RATE]) + route.speed;
    const embed_i64 speed = (moved_speed > 0) ? moved_speed : 0;
    // the wave goes round in 32 bits
    voice->wave += (embed_u32)((embed_u64)speed * WAVE_HERTZ / 100ULL) * count;

    const embed_i64 ratio = offset_taken(synth, voice, synth_ratio(pitch_of(synth, voice, &route, wave)));
    glide_stepped(synth, voice, count);
    // the rate of a recording is below 2^20, and the ratio is at most 2^38
    const embed_u64 rate = ((embed_u64)voice->sample->rate << 30u) / SYNTH_RATE;
    const embed_u64 step =
        (rate * (embed_u64)((ratio > (64LL << SYNTH_ONE_BITS)) ? (64LL << SYNTH_ONE_BITS) : ratio)) >> 22u;

    const embed_i64 plain = level_of(synth, voice, &route, wave);
    const embed_u64 attack = time_frames(s_attacks, voice->zone->attack, page[CANVAS_ATTACK], CONTROL_TIMES - 1u);
    const embed_i64 envelope = envelope_stepped(synth, voice, count, fades, attack);
    embed_i64 next[SYNTH_BUSES][SYNTH_SIDES] = {0};
    if (envelope > 0)
    {
        gains_made(synth, voice, (plain * envelope) >> SYNTH_ONE_BITS, next);
    }
    // a recording with no attack begins at its level, and thus its first moment is whole
    const int whole = first && (attack == 0ULL);
    embed_i64 change[SYNTH_BUSES][SYNTH_SIDES];
    for (embed_u32 bus = 0u; bus < SYNTH_BUSES; bus += 1u)
    {
        for (embed_u32 side = 0u; side < SYNTH_SIDES; side += 1u)
        {
            voice->gain[bus][side] = whole ? next[bus][side] : voice->gain[bus][side];
            change[bus][side] = (next[bus][side] - voice->gain[bus][side]) / (embed_i64)count;
        }
    }

    const embed_i64 moved = route.cutoff + (route.wave_cutoff * wave / 32768);
    const embed_i64 closed = ((embed_i64)page[CANVAS_CUTOFF] - 64) * CUTOFF_STEP;
    // a recording has no more than its own top, and thus a filter with no cutoff of its own does not open
    const embed_i64 way = moved + closed;
    const int own = voice->cutoff != 0;
    const int filters = own || (way < 0);
    embed_i64 factor[3] = {0};
    if (filters)
    {
        const embed_i64 resonance = (embed_i64)page[CANVAS_RESONANCE] - (own ? RESONANCE_FLAT : 0);
        filter_made(own ? (voice->cutoff + way) : open_cutoff(-way), resonance, factor);
    }

    const int loops = voice_loops(voice);
    const embed_u64 loop_end = ((embed_u64)voice->zone->loop_end + 1ULL) << 32u;
    const embed_u64 loop_length = loop_end - ((embed_u64)voice->zone->loop_start << 32u);
    const embed_u64 end = (embed_u64)voice->sample->count << 32u;
    const embed_u64 fade = loops ? loop_fade(voice) : 0ULL;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        if (loops && (voice->at >= loop_end))
        {
            voice->at -= loop_length * (((voice->at - loop_end) / loop_length) + 1ULL);
            voice->looped = 1u;
        }
        if (voice->at >= end)
        {
            return 0;
        }
        embed_i64 side[SYNTH_SIDES];
        if (fade != 0ULL)
        {
            fade_taken(voice, loop_end - (fade << 32u), fade, loop_length, side);
        }
        else
        {
            sample_taken(voice, voice->at, loops, side);
        }
        for (embed_u32 one = 0u; one < SYNTH_SIDES; one += 1u)
        {
            const embed_i64 value = filters ? filtered(factor, voice->kept[one], side[one]) : side[one];
            if (!filters)
            {
                // a filter that closes later goes on from the sound, and thus it makes no click
                voice->kept[one][0] = 0;
                voice->kept[one][1] = side[one] * 64;
            }
            for (embed_u32 bus = 0u; bus < SYNTH_BUSES; bus += 1u)
            {
                voice->gain[bus][one] += change[bus][one];
                synth->bus[bus][one][at] += (value * voice->gain[bus][one]) >> SYNTH_ONE_BITS;
            }
        }
        voice->at += step;
    }
    return envelope >= 0;
}

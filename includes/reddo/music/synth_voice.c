// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// synth_voice.c: the sound of one voice (synth.h). The controllers give a pitch, a cutoff and a level for each block.
// The level goes in a straight line from that of the block before.
//
// The curves of the level and of the pan are those of the machine. The level goes with the square of the velocity, of
// the volume and of the expression. The manual gives the ranges of the routes. The times of the envelope double for
// each 8 steps of a change of the tone, near the measured ones. The speed of the vibrato and of the glide are of this
// module
#include "synth.h"

#include "voice_tables.h"

// the cents of 1/100 dB of a level with 8 bits after the point, in 1/1000. A dB is 1200 / 6.0206 cents
#define CENTIBEL_CENTS 510250
// the cents that an envelope falls in its whole time, near 96 dB for a decay and 72 dB for a release
#define FALL_DECAY (19200LL * SYNTH_CENT)
#define FALL_RELEASE (14400LL * SYNTH_CENT)
// the frames of the fade of a voice that stops at once, and the frames of 1 ms
#define FADE_FRAMES 576u
#define MS_FRAMES 48u
// the least release, in ms, so that the end of a note makes no click
#define RELEASE_LEAST 4u
// the steps of a change of the tone that double a time, and the cents of a step of the cutoff
#define STEPS_DOUBLE 8
#define CUTOFF_STEP (75 * SYNTH_CENT)
// the cutoff of a recording with no filter of its own, 10 kHz as cents above 16 Hz, and the last one of the table
#define CUTOFF_OPEN (11100 * SYNTH_CENT)
#define CUTOFF_LAST (12600 * SYNTH_CENT)
// the steps of the wave of the vibrato in a frame for 1 Hz, and its speed in 1/100 Hz
#define WAVE_HERTZ 89478u
#define VIBRATO_SPEED 550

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
    VoiceRoute route = {.level = 1LL << SYNTH_ONE_BITS, .speed = VIBRATO_SPEED};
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

// The time `ms` in frames, with the change `change` of the tone, 64 for none
static embed_u64 time_frames(embed_u32 ms, embed_u32 change)
{
    const embed_i64 ratio = synth_ratio(((embed_i64)change - 64) * 1200 * SYNTH_CENT / STEPS_DOUBLE);
    // the ratio is not below 0
    return (((embed_u64)ms * MS_FRAMES) * (embed_u64)(ratio >> 8)) >> (SYNTH_ONE_BITS - 8u);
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
    // a change of the depth of the vibrato gives a tone with none its own, up to 50 cents
    const embed_i64 own =
        (page[CANVAS_VIBRATO_DEPTH] > 64u) ? (((embed_i64)page[CANVAS_VIBRATO_DEPTH] - 64) * 50 / 63) : 0;
    const embed_u64 delay =
        (page[CANVAS_VIBRATO_DELAY] > 64u) ? ((page[CANVAS_VIBRATO_DELAY] - 64ULL) * 1200ULL) : 0ULL;
    const embed_i64 depth = route->wave_pitch + ((voice->sound_for >= delay) ? (own * SYNTH_CENT) : 0);
    return cents + route->pitch + voice->glide + (depth * wave / 32768);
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
    // the four values have 28 bits, and 127^4 is the most of them
    const embed_i64 values = velocity * page[CANVAS_VOLUME] * part->expression * master;
    embed_i64 level = (values << SYNTH_ONE_BITS) / (127LL * 127LL * 127LL * 127LL);
    if (voice->drums != 0u)
    {
        level = level * drum_setting(synth, voice, CANVAS_DRUM_LEVEL) / 127;
    }
    level = (level * level) >> SYNTH_ONE_BITS;
    level = (level * synth_ratio((embed_i64)voice->volume * CENTIBEL_CENTS / 1000)) >> SYNTH_ONE_BITS;
    // a wave of the level goes down from the level and back
    const embed_i64 down = (route->wave_level * (32768 - wave)) >> 16;
    const embed_i64 routes = route->level - down;
    level = (routes > 0) ? ((level * routes) >> SYNTH_ONE_BITS) : 0;
    // the soft pedal takes up to 3 dB
    return level - (level * part->soft * 3 / 1270);
}

// The next `count` frames of the envelope of `voice`. The answer is its level at their end, or -1 for a voice at its
// end
static embed_i64 envelope_stepped(const Synth *synth, SynthVoice *voice, embed_u32 count, int fades)
{
    const embed_u8 *const page = part_page(synth, voice);
    const ToneZone *const zone = voice->zone;
    const embed_u64 attack = time_frames(zone->attack, page[CANVAS_ATTACK]);
    const embed_u64 hold = attack + ((embed_u64)zone->hold * MS_FRAMES);
    voice->sound_for += count;
    const int released = (voice->released != 0u) && (zone->loop != TONE_LOOP_SHOT);
    if (fades)
    {
        voice->fall += FALL_DECAY * count / FADE_FRAMES;
    }
    else if (released)
    {
        const embed_u32 ms = (zone->release > RELEASE_LEAST) ? zone->release : RELEASE_LEAST;
        const embed_u64 frames = time_frames(ms, page[CANVAS_RELEASE]);
        // the least time is that of RELEASE_LEAST, and the count of the frames fits 63 bits
        voice->fall += FALL_RELEASE * count / (embed_i64)((frames > 192ULL) ? frames : 192ULL);
    }
    else if ((voice->sound_for > hold) && (zone->sustain < 1000u))
    {
        // a sustain of 0 goes down for all of the decay
        const embed_u64 frames = time_frames(zone->decay, page[CANVAS_DECAY]) + 1ULL;
        embed_i64 most = 0;
        while ((most < FALL_DECAY) && (synth_ratio(-most) > ((embed_i64)zone->sustain << SYNTH_ONE_BITS) / 1000))
        {
            most += 25 * SYNTH_CENT;
        }
        const embed_i64 fall = voice->fall + (FALL_DECAY * count / (embed_i64)frames);
        voice->fall = (fall < most) ? fall : most;
    }
    if (voice->fall >= FALL_DECAY)
    {
        return -1;
    }
    const embed_i64 level = synth_ratio(-voice->fall);
    // the place inside the attack is below its frames, and the level has SYNTH_ONE_BITS
    return (voice->sound_for < attack) ? (level * (embed_i64)voice->sound_for / (embed_i64)attack) : level;
}

// the gain of a side for the pan `pan`, from 0 to 127
static embed_i64 pan_gain(embed_i64 pan, embed_u32 side)
{
    // the pan is not below 0
    const embed_u32 step = (embed_u32)pan >> 3u;
    const embed_i64 inside = pan & 7;
    // the last step is from 120 to 127
    const embed_i64 width = (step == 15u) ? 7 : 8;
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
        const embed_i64 out = (level * pan_gain(pan, side)) >> 15u;
        gain[SYNTH_BUS_OUT][side] = out;
        gain[SYNTH_BUS_REVERB][side] = out * reverb / 127;
        gain[SYNTH_BUS_CHORUS][side] = out * chorus / 127;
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

// the samples of each side of the recording at the place of `voice`, through the weights of its share of a frame
static void sample_taken(const SynthVoice *voice, int loops, embed_i64 *side)
{
    const ToneSample *const sample = voice->sample;
    // the first weight goes to 7 frames before the place
    const embed_i64 first = (embed_i64)(voice->at >> 32u) - ((embed_i64)(VOICE_TAPS / 2u) - 1);
    const embed_u32 share = (embed_u32)voice->at;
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

// The three numbers of a filter with the cutoff `cutoff` and the change `resonance` of the tone, with SYNTH_ONE_BITS
static void filter_made(embed_i64 cutoff, embed_u32 resonance, embed_i64 *factor)
{
    const embed_i64 place = (cutoff < 0) ? 0 : ((cutoff > CUTOFF_LAST) ? CUTOFF_LAST : cutoff);
    // the last place of the table has no place after it
    const embed_i64 step = place / (100 * SYNTH_CENT);
    const embed_i64 from = s_cutoffs[step];
    const embed_i64 to = s_cutoffs[(step < (embed_i64)(VOICE_CUTOFFS - 1u)) ? (step + 1) : step];
    const embed_i64 tangent = from + ((to - from) * (place % (100 * SYNTH_CENT)) / (100 * SYNTH_CENT));
    // the damping is 1.414 with no change. 12 steps of the resonance halve it
    const embed_i64 damping = (synth_ratio((600 - (((embed_i64)resonance - 64) * 100)) * SYNTH_CENT));
    const embed_i64 one = 1LL << SYNTH_ONE_BITS;
    const embed_i64 sum =
        one + ((tangent * (tangent + ((damping > (2 * one)) ? (2 * one) : damping))) >> SYNTH_ONE_BITS);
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

// the glide of `voice` `count` frames nearer to its key. 14 steps of the time double it
static void glide_stepped(const Synth *synth, SynthVoice *voice, embed_u32 count)
{
    if (voice->glide == 0)
    {
        return;
    }
    const embed_i64 slow =
        synth_ratio((embed_i64)synth->canvas.part[voice->part].portamento_time * 1200 * SYNTH_CENT / 14);
    // an octave takes 10 ms at the time 0
    const embed_i64 step = (((1200LL * SYNTH_CENT * count / 480) << SYNTH_ONE_BITS) / slow) + 1;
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
    const embed_i64 speed_change = synth_ratio(((embed_i64)page[CANVAS_VIBRATO_RATE] - 64) * 1200 * SYNTH_CENT / 32);
    const embed_i64 speed = (((route.speed > 0) ? route.speed : 0) * speed_change) >> SYNTH_ONE_BITS;
    // the wave goes round in 32 bits
    voice->wave += (embed_u32)((embed_u64)speed * WAVE_HERTZ / 100ULL) * count;

    const embed_i64 ratio = synth_ratio(pitch_of(synth, voice, &route, wave));
    glide_stepped(synth, voice, count);
    // the rate of a recording is below 2^20, and the ratio is at most 2^38
    const embed_u64 rate = ((embed_u64)voice->sample->rate << 30u) / SYNTH_RATE;
    const embed_u64 step =
        (rate * (embed_u64)((ratio > (64LL << SYNTH_ONE_BITS)) ? (64LL << SYNTH_ONE_BITS) : ratio)) >> 22u;

    const embed_i64 plain = level_of(synth, voice, &route, wave);
    const embed_i64 envelope = envelope_stepped(synth, voice, count, fades);
    embed_i64 next[SYNTH_BUSES][SYNTH_SIDES] = {0};
    if (envelope > 0)
    {
        gains_made(synth, voice, (plain * envelope) >> SYNTH_ONE_BITS, next);
    }
    // a recording with no attack begins at its level, and thus its first moment is whole
    const int whole = first && (voice->zone->attack == 0u);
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
    const int filters = (voice->cutoff != 0) || (way < 0);
    embed_i64 factor[3] = {0};
    if (filters)
    {
        filter_made(((voice->cutoff != 0) ? voice->cutoff : CUTOFF_OPEN) + way, page[CANVAS_RESONANCE], factor);
    }

    const int loops = voice_loops(voice);
    const embed_u64 loop_end = ((embed_u64)voice->zone->loop_end + 1ULL) << 32u;
    const embed_u64 loop_length = loop_end - ((embed_u64)voice->zone->loop_start << 32u);
    const embed_u64 end = (embed_u64)voice->sample->count << 32u;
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
        sample_taken(voice, loops, side);
        for (embed_u32 one = 0u; one < SYNTH_SIDES; one += 1u)
        {
            const embed_i64 value = filters ? filtered(factor, voice->kept[one], side[one]) : side[one];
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

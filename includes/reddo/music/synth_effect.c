// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// synth_effect.c: the reverb and the chorus of the module (synth.h). Their settings are those of the manual, and this
// file makes their sound.
//
// A room, a hall or a plate is a set of eight lines, each of another length. What comes out of them mixes and goes in
// again, a little less loud and with less of its top. The time of its fall is the measured one for each type and each
// setting of the time. The two delays are one line for each side.
//
// The chorus is a line whose place of the read goes back and forth, a quarter of a turn apart on the two sides
#include "synth.h"

// the characters of the reverb that are delays
#define REVERB_DELAY 6u
#define REVERB_PANNED 7u
// the frames of a step of the time of a delay, 3.4 ms, as the fall of the machine gives it
#define ECHO_STEP 163u
// the bits after the point of the numbers here
#define PART_BITS 16u
#define PART_ONE (1LL << PART_BITS)
// the frames of a step of the delay and of the depth of the chorus, with PART_BITS, near 0.15 ms and 0.1 ms
#define CHORUS_DELAY_STEP 471859
#define CHORUS_DEPTH_STEP 314572
// the turn of the chorus in a frame for a step of its rate, 0.122 Hz
#define CHORUS_RATE_STEP 10916u

// The lengths of the lines at the size 1, in frames, with no factor that two of them have. Then those of the lines that
// smear the sound before them
static const embed_u16 s_lines[SYNTH_LINES] = {1433u, 1601u, 1867u, 2053u, 2251u, 2399u, 2617u, 2797u};
static const embed_u16 s_smears[SYNTH_SMEARS] = {241u, 557u, 911u};
// The size of each character in 1/64, and its fall as a part of that of the hall 2, in 1/1024, from the measured times
static const embed_u16 s_sizes[REVERB_DELAY] = {26u, 32u, 40u, 60u, 80u, 46u};
static const embed_u16 s_falls[REVERB_DELAY] = {546u, 1024u, 898u, 855u, 1024u, 555u};
// The fall of 60 dB of the hall 2 at the times 0, 32, 64, 96 and 128, in ms. The filter of the lines takes a part of
// the long ones, and thus those are above the measured times
static const embed_u16 s_times[5] = {510u, 990u, 1950u, 4750u, 7300u};
// the level of each character against that of the hall 1, in 1/64, near the measured tails
static const embed_u16 s_levels[REVERB_DELAY] = {22u, 36u, 42u, 64u, 52u, 32u};

// the fall of 60 dB in ms for the character `character` and the time `time`
static embed_i64 fall_of(embed_u32 character, embed_u32 time)
{
    const embed_i64 from = s_times[time >> 5u];
    const embed_i64 to = s_times[(time >> 5u) + 1u];
    return (from + ((to - from) * (embed_i64)(time & 31u) / 32)) * s_falls[character] / 1024;
}

// `value` through a filter of one step with the share `share` of the new value, whose last value is at `kept`
static embed_i64 smoothed(embed_i64 *kept, embed_i64 value, embed_i64 share)
{
    // the kept value has 8 bits more than the sample
    *kept += (((value * 256) - *kept) * share) >> PART_BITS;
    return *kept >> 8;
}

// the share of the new value of the filter before the reverb, for its setting from 0, open, to 7
static embed_i64 entry_share(embed_u32 setting)
{
    return PART_ONE - ((embed_i64)setting * 7200);
}

// a sample of 24 bits with room above it, kept inside 32 bits where a line grows
static embed_i32 bounded(embed_i64 value)
{
    return (embed_i32)((value > 0x7fffffff) ? 0x7fffffff : ((value < -0x7fffffff) ? -0x7fffffff : value));
}

// the frames of a room, a hall or a plate, from the bus of the reverb onto the output
static void room_played(Synth *synth, embed_u32 count, embed_u32 character, embed_i64 level)
{
    const embed_u8 *const patch = synth->canvas.map[CANVAS_PAGE_PATCH];
    SynthEffect *const effect = &synth->effect;
    const embed_i64 fall = fall_of(character, patch[CANVAS_REVERB_TIME]);
    const embed_i64 share = entry_share(patch[CANVAS_REVERB_FILTER]);
    // the plate is brighter than the rooms and the halls
    const embed_i64 top = (character == 5u) ? 52000 : 36000;
    const embed_i64 loud = level * s_levels[character] / 64;
    embed_u32 length[SYNTH_LINES];
    embed_i64 again[SYNTH_LINES];
    for (embed_u32 line = 0u; line < SYNTH_LINES; line += 1u)
    {
        length[line] = ((embed_u32)s_lines[line] * s_sizes[character]) / 64u;
        // 60 dB are 11959 cents, over the frames of the fall
        again[line] = synth_ratio(-(11959LL * SYNTH_CENT * length[line] / (fall * (embed_i64)(SYNTH_RATE / 1000u))));
    }
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        const embed_u32 now = effect->at + at;
        const embed_i64 left = smoothed(&effect->entry[0], synth->bus[SYNTH_BUS_REVERB][0][at], share);
        const embed_i64 right = smoothed(&effect->entry[1], synth->bus[SYNTH_BUS_REVERB][1][at], share);
        embed_i64 middle = (left + right) / 2;
        for (embed_u32 smear = 0u; smear < SYNTH_SMEARS; smear += 1u)
        {
            embed_i32 *const line = effect->smear[smear];
            const embed_i64 old = line[(now - s_smears[smear]) % SYNTH_SMEAR_FRAMES];
            const embed_i64 in = middle - ((old * 5) / 8);
            line[now % SYNTH_SMEAR_FRAMES] = bounded(in);
            middle = old + ((in * 5) / 8);
        }
        embed_i64 out[SYNTH_LINES];
        embed_i64 sum = 0;
        for (embed_u32 line = 0u; line < SYNTH_LINES; line += 1u)
        {
            const embed_i64 old = effect->line[line][(now - length[line]) % SYNTH_LINE_FRAMES];
            out[line] = (smoothed(&effect->damped[line], old, top) * again[line]) >> SYNTH_ONE_BITS;
            sum += out[line];
        }
        const embed_i64 apart = (left - right) / 2;
        embed_i64 side[SYNTH_SIDES] = {0};
        for (embed_u32 line = 0u; line < SYNTH_LINES; line += 1u)
        {
            // each line gets its own sound less a quarter of the sum, which keeps the strength of all of them
            const embed_i64 in = middle + (((line & 2u) != 0u) ? apart : -apart);
            effect->line[line][now % SYNTH_LINE_FRAMES] = bounded(out[line] - (sum / 4) + (in / 2));
            side[line & 1u] += ((line & 4u) != 0u) ? -out[line] : out[line];
        }
        synth->bus[SYNTH_BUS_OUT][0][at] += (side[0] * loud) >> PART_BITS;
        synth->bus[SYNTH_BUS_OUT][1][at] += (side[1] * loud) >> PART_BITS;
    }
}

// the frames of a delay. In the panned one, each side comes back on the other
static void echo_played(Synth *synth, embed_u32 count, embed_u32 character, embed_i64 level)
{
    const embed_u8 *const patch = synth->canvas.map[CANVAS_PAGE_PATCH];
    SynthEffect *const effect = &synth->effect;
    const embed_u32 length = (patch[CANVAS_REVERB_TIME] * ECHO_STEP) + 1u;
    const embed_i64 again = patch[CANVAS_REVERB_FEEDBACK];
    const embed_i64 share = entry_share(patch[CANVAS_REVERB_FILTER]);
    const int panned = character == REVERB_PANNED;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        const embed_u32 now = effect->at + at;
        const embed_i64 left = effect->echo[0][(now - length) % SYNTH_ECHO_FRAMES];
        const embed_i64 right = effect->echo[1][(now - length) % SYNTH_ECHO_FRAMES];
        const embed_i64 in_left = smoothed(&effect->entry[0], synth->bus[SYNTH_BUS_REVERB][0][at], share);
        const embed_i64 in_right = smoothed(&effect->entry[1], synth->bus[SYNTH_BUS_REVERB][1][at], share);
        // the panned delay takes both sides on the left one, and the sound then goes from side to side
        const embed_i64 to_left =
            panned ? (in_left + in_right + (right * again / 127)) : (in_left + (left * again / 127));
        const embed_i64 to_right = panned ? (left * again / 127) : (in_right + (right * again / 127));
        effect->echo[0][now % SYNTH_ECHO_FRAMES] = bounded(to_left);
        effect->echo[1][now % SYNTH_ECHO_FRAMES] = bounded(to_right);
        synth->bus[SYNTH_BUS_OUT][0][at] += (left * level) >> PART_BITS;
        synth->bus[SYNTH_BUS_OUT][1][at] += (right * level) >> PART_BITS;
    }
}

// the frames of the chorus, onto the output and onto the bus of the reverb
static void chorus_played(Synth *synth, embed_u32 count)
{
    const embed_u8 *const patch = synth->canvas.map[CANVAS_PAGE_PATCH];
    SynthEffect *const effect = &synth->effect;
    const embed_i64 level = patch[CANVAS_CHORUS_LEVEL];
    const embed_i64 again = patch[CANVAS_CHORUS_FEEDBACK];
    const embed_i64 send = patch[CANVAS_CHORUS_TO_REVERB];
    const embed_i64 share = entry_share(patch[CANVAS_CHORUS_FILTER]);
    const embed_i64 middle = ((embed_i64)patch[CANVAS_CHORUS_DELAY] * CHORUS_DELAY_STEP) + (2 * PART_ONE);
    const embed_i64 depth = (embed_i64)patch[CANVAS_CHORUS_DEPTH] * CHORUS_DEPTH_STEP;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        const embed_u32 now = effect->at + at;
        effect->wave += patch[CANVAS_CHORUS_RATE] * CHORUS_RATE_STEP;
        for (embed_u32 side = 0u; side < SYNTH_SIDES; side += 1u)
        {
            const embed_i64 wave = synth_sine(effect->wave + (side << 30u));
            // the way back is at least 2 frames, and far below the frames of the line
            const embed_u64 back = (embed_u64)(middle + ((depth * (32768 + wave)) >> 16));
            const embed_u32 whole = (embed_u32)(back >> PART_BITS);
            const embed_i64 part = (embed_i64)(back & 0xffffULL);
            const embed_i32 *const line = effect->chorus[side];
            const embed_i64 near = line[(now - whole) % SYNTH_CHORUS_FRAMES];
            const embed_i64 far = line[(now - whole - 1u) % SYNTH_CHORUS_FRAMES];
            const embed_i64 out = near + (((far - near) * part) >> PART_BITS);
            const embed_i64 in = smoothed(&effect->chorus_entry[side], synth->bus[SYNTH_BUS_CHORUS][side][at], share);
            effect->chorus[side][now % SYNTH_CHORUS_FRAMES] = bounded(in + (out * again / 128));
            synth->bus[SYNTH_BUS_OUT][side][at] += out * level / 64;
            synth->bus[SYNTH_BUS_REVERB][side][at] += out * send / 127;
        }
    }
}

void synth_effects_played(Synth *synth, embed_u32 count)
{
    const embed_u8 *const patch = synth->canvas.map[CANVAS_PAGE_PATCH];
    const embed_u32 character = patch[CANVAS_REVERB_CHARACTER];
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        for (embed_u32 side = 0u; side < SYNTH_SIDES; side += 1u)
        {
            synth->bus[SYNTH_BUS_CHORUS][side][at] +=
                synth->bus[SYNTH_BUS_REVERB][side][at] * patch[CANVAS_REVERB_TO_CHORUS] / 127;
        }
    }
    chorus_played(synth, count);
    // the level 64 is half of the sound of the lines
    const embed_i64 level = (embed_i64)patch[CANVAS_REVERB_LEVEL] * PART_ONE / 128;
    if (character >= REVERB_DELAY)
    {
        echo_played(synth, count, character, level);
    }
    else
    {
        room_played(synth, count, character, level);
    }
    synth->effect.at += count;
}

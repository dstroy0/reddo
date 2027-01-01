// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// mix_test.c: the check of the mixer. A route has a null test: its sound and the same sound with its sign turned meet
// in the master, and nothing stays. Groups, sends and late work each have one.
//
// Then the levels, the pan, the solo and the mute each give a known answer. Last, random mixes give the same samples on
// one thread and on many, and for calls of each length.
//
// A key goes to the work of its channel and not into its sound. It waits for late work as each feed does, and it plays
// for a channel with its solo on
#include "../../../../../../includes/reddo/music/mix.h"
#include "../../../../../../includes/reddo/music/synth.h"
#include "../../../check/check.h"
#include "base/pool/pool.h"

#define FRAMES 9000u
#define LATE_MOST 4096u
#define RANDOM_MIXES 24u
#define RANDOM_CHANNELS 40u

// a source of noise that starts at a seed, and work that answers late with its input
typedef struct
{
    embed_u32 seed;
    embed_u32 value;
    embed_u32 late;
    embed_u32 at;
    embed_u32 ends;
    embed_i64 kept[MIX_SIDES][LATE_MOST];
} TestWork;

static Mix s_mix;
static TestWork s_work[MIX_CHANNELS];
static embed_i32 s_out[FRAMES * MIX_SIDES];
static embed_i32 s_again[FRAMES * MIX_SIDES];
static embed_u32 s_random = 1u;

static embed_u32 random_next(embed_u32 *value)
{
    *value = (*value * 1664525u) + 1013904223u;
    return *value >> 8u;
}

// noise of 23 bits on both sides, silent from the frame `ends` on
static int noise_work(void *context, embed_i64 *const side[MIX_SIDES], embed_u32 count, int sounds)
{
    TestWork *const work = (TestWork *)context;
    int loud = sounds;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        for (embed_u32 one = 0u; (work->at < work->ends) && (one < MIX_SIDES); one += 1u)
        {
            side[one][at] += ((embed_i64)(random_next(&work->value) & 0x7fffffu) - 0x400000) * (1 << MIX_FINER_BITS);
            loud = 1;
        }
        work->at += 1u;
    }
    return loud;
}

// the input, `late` frames later
static int late_work(void *context, embed_i64 *const side[MIX_SIDES], embed_u32 count, int sounds)
{
    TestWork *const work = (TestWork *)context;
    (void)sounds;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        for (embed_u32 one = 0u; one < MIX_SIDES; one += 1u)
        {
            const embed_i64 now = side[one][at];
            side[one][at] = work->kept[one][work->at % work->late];
            work->kept[one][work->at % work->late] = now;
        }
        work->at += 1u;
    }
    return 1;
}

static void begun(embed_u32 channels)
{
    mix_ended(&s_mix);
    s_mix = (Mix){.channels = channels};
}

static void source(embed_u32 channel, embed_u32 seed)
{
    s_work[channel] = (TestWork){.seed = seed, .value = seed, .ends = 0xffffffffu};
    s_mix.channel[channel].work = noise_work;
    s_mix.channel[channel].context = &s_work[channel];
}

static void late(embed_u32 channel, embed_u32 frames)
{
    s_work[channel] = (TestWork){.late = frames};
    s_mix.channel[channel].work = late_work;
    s_mix.channel[channel].context = &s_work[channel];
    s_mix.channel[channel].late = frames;
}

static void feed(embed_u32 from, embed_u32 to, embed_i32 level, embed_u32 before)
{
    s_mix.feed[s_mix.feeds] = (MixFeed){.from = from, .to = to, .level = level, .before = before};
    s_mix.feeds += 1u;
}

static embed_u32 peak(embed_u32 from, embed_u32 end, embed_u32 side)
{
    embed_u32 most = 0u;
    for (embed_u32 at = from; at < end; at += 1u)
    {
        const embed_i32 value = s_out[(at * MIX_SIDES) + side];
        const embed_u32 size = (embed_u32)((value < 0) ? -value : value);
        most = (size > most) ? size : most;
    }
    return most;
}

// a play that found no cell, which no play of this check can be
static void check_whole(embed_u32 answer)
{
    if (answer != MIX_READY)
    {
        check_that(0, "a play has a cell for its work");
    }
}

// the largest sample of the mix as it is now, on both sides
static embed_u32 played_peak(void)
{
    check_whole(mix_played(&s_mix, s_out, FRAMES));
    const embed_u32 left = peak(0u, FRAMES, 0u);
    const embed_u32 right = peak(0u, FRAMES, 1u);
    return (left > right) ? left : right;
}

static int ready_peak(embed_u32 *most)
{
    const int ready = mix_ready(&s_mix) == MIX_READY;
    *most = ready ? played_peak() : 0u;
    return ready;
}

static void routes_checked(void)
{
    embed_u32 most = 0u;
    // one channel at full level is its source, bit for bit
    begun(2u);
    source(1u, 7u);
    feed(1u, MIX_MASTER, 0, 0u);
    int same = ready_peak(&most);
    embed_u32 value = 7u;
    for (embed_u32 at = 0u; at < (FRAMES * MIX_SIDES); at += 1u)
    {
        same = same && (s_out[at] == ((embed_i32)(random_next(&value) & 0x7fffffu) - 0x400000));
    }
    check_that(same, "a channel at the full level gives its source bit for bit");
    // the same source through two groups, and once more with its sign turned
    begun(5u);
    source(1u, 9u);
    source(2u, 9u);
    s_mix.channel[2].turned = 1u;
    feed(1u, 3u, 0, 0u);
    feed(3u, 4u, 0, 0u);
    feed(4u, MIX_MASTER, 0, 0u);
    feed(2u, MIX_MASTER, 0, 0u);
    check_that(ready_peak(&most) && (most == 0u), "a route through two groups leaves nothing against the direct one");
    // a send at half the level from before the fader, twice, against the output
    begun(5u);
    source(1u, 11u);
    source(2u, 11u);
    s_mix.channel[1].level = MIX_SILENT;
    s_mix.channel[2].turned = 1u;
    feed(1u, 3u, -1200 * SYNTH_CENT, 1u);
    feed(1u, 4u, -1200 * SYNTH_CENT, 1u);
    feed(3u, MIX_MASTER, 0, 0u);
    feed(4u, MIX_MASTER, 0, 0u);
    feed(2u, MIX_MASTER, 0, 0u);
    check_that(ready_peak(&most) && (most <= 1u), "two sends at half the level are the whole sound");
    // the feeds name channels that are not there, and then they close a circle
    begun(3u);
    feed(1u, 3u, 0, 0u);
    const int apart = mix_ready(&s_mix) == MIX_NO_CHANNEL;
    begun(4u);
    feed(1u, 2u, 0, 0u);
    feed(2u, 3u, 0, 0u);
    feed(3u, 1u, MIX_SILENT, 1u);
    feed(3u, MIX_MASTER, 0, 0u);
    check_that(apart && (mix_ready(&s_mix) == MIX_CIRCLE), "a feed to no channel and a circle do not play");
    begun(2u);
    feed(1u, 1u, 0, 0u);
    check_that(mix_ready(&s_mix) == MIX_CIRCLE, "a channel does not feed itself");
}

static void delays_checked(void)
{
    embed_u32 most = 0u;
    static const embed_u32 s_lates[] = {1u, 511u, 512u, 513u, 4000u};
    int even = 1;
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(s_lates) / EMBED_SIZEOF(s_lates[0])); at += 1u)
    {
        // the way through the effect is late, and the direct way waits for it
        begun(4u);
        source(1u, 13u);
        source(2u, 13u);
        late(3u, s_lates[at]);
        s_mix.channel[2].turned = 1u;
        feed(1u, 3u, 0, 0u);
        feed(3u, MIX_MASTER, 0, 0u);
        feed(2u, MIX_MASTER, 0, 0u);
        even = even && ready_peak(&most) && (most == 0u) && (s_mix.late == s_lates[at]);
    }
    check_that(even, "a late effect leaves nothing against the direct way, and the mix has its delay");
    // two effects one after the other, a third beside them, and a send from before the fader
    begun(7u);
    source(1u, 17u);
    source(2u, 17u);
    late(3u, 100u);
    late(4u, 1700u);
    late(5u, 900u);
    s_mix.channel[2].turned = 1u;
    feed(1u, 3u, 0, 0u);
    feed(3u, 4u, 0, 0u);
    feed(4u, MIX_MASTER, 0, 0u);
    feed(2u, 5u, 0, 1u);
    feed(5u, 6u, 0, 0u);
    feed(6u, MIX_MASTER, 0, 0u);
    check_that(ready_peak(&most) && (most == 0u) && (s_mix.late == 1800u),
               "late effects in a row meet one beside them");
    // the master waits for its own work too, and its sound starts after the delay
    begun(2u);
    source(1u, 19u);
    late(MIX_MASTER, 300u);
    feed(1u, MIX_MASTER, 0, 0u);
    const int starts = ready_peak(&most) && (s_mix.late == 300u) && (peak(0u, 300u, 0u) == 0u);
    check_that(starts && (peak(300u, 400u, 0u) != 0u), "the delay of the mix has that of the master");
}

// the key in place of the sound
static int key_work(void *context, embed_i64 *const side[MIX_INPUTS], embed_u32 count, int sounds)
{
    (void)context;
    (void)sounds;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        side[0][at] = side[MIX_KEY][at];
        side[1][at] = side[MIX_KEY + 1u][at];
    }
    return 1;
}

static void key(embed_u32 from, embed_u32 to)
{
    feed(from, to, 0, 0u);
    s_mix.feed[s_mix.feeds - 1u].key = 1u;
}

static void keys_checked(void)
{
    embed_u32 most = 0u;
    // the channel 3 gives its key from the source 1, and not its sound from the source 2
    begun(5u);
    source(1u, 5u);
    source(2u, 6u);
    s_mix.channel[3].work = key_work;
    s_mix.channel[1].level = MIX_SILENT;
    feed(1u, 0u, 0, 0u);
    feed(2u, 3u, 0, 0u);
    feed(1u, 3u, 0, 1u);
    s_mix.feed[s_mix.feeds - 1u].key = 1u;
    feed(3u, 0u, 0, 0u);
    source(4u, 5u);
    s_mix.channel[4].turned = 1u;
    feed(4u, 0u, 0, 0u);
    check_that(ready_peak(&most) && (most == 0u), "a key comes to the work of its channel, apart from the sound");
    // with no key, the work listens to the sound
    begun(4u);
    source(1u, 5u);
    s_mix.channel[2].work = key_work;
    feed(1u, 2u, 0, 0u);
    feed(2u, 0u, 0, 0u);
    source(3u, 5u);
    s_mix.channel[3].turned = 1u;
    feed(3u, 0u, 0, 0u);
    check_that(ready_peak(&most) && (most == 0u), "a channel with no key listens to its sound");
    // the sound comes 700 frames late, and the key waits for it
    begun(6u);
    source(1u, 5u);
    late(2u, 700u);
    s_mix.channel[3].work = key_work;
    feed(1u, 2u, 0, 0u);
    feed(2u, 3u, 0, 0u);
    key(1u, 3u);
    feed(3u, 0u, 0, 0u);
    source(4u, 5u);
    s_mix.channel[4].turned = 1u;
    feed(4u, 0u, 0, 0u);
    check_that(ready_peak(&most) && (most == 0u) && (s_mix.late == 700u), "a key waits for a sound that comes late");
    // the solo of the sound leaves its key on, which comes through a group, and the source of the key does not play
    begun(5u);
    source(1u, 5u);
    source(2u, 6u);
    s_mix.channel[3].work = key_work;
    s_mix.channel[2].soloed = 1u;
    feed(1u, 4u, 0, 0u);
    feed(4u, 0u, 0, 0u);
    feed(2u, 3u, 0, 0u);
    key(4u, 3u);
    feed(3u, 0u, 0, 0u);
    const int solo = ready_peak(&most);
    const embed_u32 alone = most;
    begun(2u);
    source(1u, 5u);
    feed(1u, 0u, 0, 0u);
    check_that(solo && ready_peak(&most) && (most == alone) && (most != 0u), "a solo leaves the key of its sound on");
}

static void levels_checked(void)
{
    embed_u32 whole = 0u;
    embed_u32 half = 0u;
    begun(2u);
    source(1u, 23u);
    feed(1u, MIX_MASTER, 0, 0u);
    int ready = ready_peak(&whole);
    source(1u, 23u);
    s_mix.channel[1].level = -1200 * SYNTH_CENT;
    ready = ready_peak(&half) && ready;
    check_that(ready && (((half * 2u) - whole) <= 2u), "a level of -1200 cents is half the sound");
    source(1u, 23u);
    s_mix.channel[1].level = 0;
    s_mix.channel[1].pan = MIX_PAN_RIGHT;
    ready = ready_peak(&half);
    const int right = ready && (peak(0u, FRAMES, 0u) == 0u) && (peak(0u, FRAMES, 1u) > 0x3f0000u);
    source(1u, 23u);
    s_mix.channel[1].pan = -MIX_PAN_RIGHT / 2;
    ready = ready_peak(&half);
    const embed_u32 left = peak(0u, FRAMES, 0u);
    const embed_u32 other = peak(0u, FRAMES, 1u);
    check_that(right && ready && (left > 0x3f0000u) && (other > (left / 2u) - 0x10000u) &&
                   (other < (left / 2u) + 0x10000u),
               "the pan takes the far side away and leaves the near one");
    // a fader that goes up while it plays has no step: its first frames are still low
    source(1u, 23u);
    s_mix.channel[1].pan = 0;
    s_mix.channel[1].level = MIX_SILENT;
    ready = ready_peak(&half) && (half == 0u);
    s_mix.channel[1].level = 0;
    ready = ready && (played_peak() > 0x3f0000u);
    check_that(ready && (peak(0u, 8u, 0u) < 0x12000u) && (peak(MIX_BLOCK, FRAMES, 0u) > 0x3f0000u),
               "a level goes to its new place in a block");
    // 200 channels at 12 dB over the full level: the sum stops at its top and does not turn over
    begun(200u);
    for (embed_u32 at = 1u; at < 200u; at += 1u)
    {
        source(at, 29u);
        s_mix.channel[at].level = 2400 * SYNTH_CENT;
        feed(at, MIX_MASTER, 2400 * SYNTH_CENT, 0u);
    }
    ready = ready_peak(&whole);
    embed_u32 value = 29u;
    for (embed_u32 at = 0u; at < (FRAMES * MIX_SIDES); at += 1u)
    {
        const embed_i32 from = (embed_i32)(random_next(&value) & 0x7fffffu) - 0x400000;
        ready = ready && ((from == 0) || ((from < 0) == (s_out[at] < 0)));
    }
    check_that(ready && (whole == 0x7fffffffu), "a sum far past the top keeps its sign");
}

// the mix of two tracks, a group with the second one, and an effect that both tracks go to
static void band(void)
{
    begun(5u);
    source(1u, 31u);
    source(2u, 37u);
    feed(1u, MIX_MASTER, 0, 0u);
    feed(2u, 3u, 0, 0u);
    feed(3u, MIX_MASTER, 0, 0u);
    feed(1u, 4u, 0, 1u);
    feed(4u, MIX_MASTER, 0, 0u);
}

// whether the mix is now `first` times the track 1 and `second` times the track 2
static int is_mix(embed_i32 first, embed_i32 second)
{
    embed_u32 most = 0u;
    int same = ready_peak(&most);
    embed_u32 one = 31u;
    embed_u32 two = 37u;
    for (embed_u32 at = 0u; at < (FRAMES * MIX_SIDES); at += 1u)
    {
        const embed_i32 from = (embed_i32)(random_next(&one) & 0x7fffffu) - 0x400000;
        const embed_i32 other = (embed_i32)(random_next(&two) & 0x7fffffu) - 0x400000;
        same = same && (s_out[at] == ((from * first) + (other * second)));
    }
    return same;
}

static void switches_checked(void)
{
    band();
    check_that(is_mix(2, 1), "a track, a send of it and a group sum up");
    band();
    s_mix.channel[1].soloed = 1u;
    check_that(is_mix(2, 0), "a track with its solo on plays with its effect");
    band();
    s_mix.channel[3].soloed = 1u;
    check_that(is_mix(0, 1), "a group with its solo on plays with the tracks that go into it");
    band();
    s_mix.channel[4].soloed = 1u;
    check_that(is_mix(1, 0), "an effect with its solo on plays what goes through it alone");
    band();
    s_mix.channel[1].muted = 1u;
    check_that(is_mix(0, 1), "a track that is off gives nothing to its sends");
    band();
    s_mix.channel[1].soloed = 1u;
    s_mix.channel[1].muted = 1u;
    check_that(is_mix(0, 0), "a track that is off stays off with its solo on");
}

// A mix from the numbers after `seed`. A feed goes from a higher channel to a lower one, and thus no circle closes
static void random_mix(embed_u32 seed)
{
    embed_u32 value = seed;
    begun(RANDOM_CHANNELS);
    for (embed_u32 at = 1u; at < RANDOM_CHANNELS; at += 1u)
    {
        MixChannel *const channel = &s_mix.channel[at];
        const embed_u32 kind = random_next(&value) % 4u;
        if ((kind == 0u) || (at > (RANDOM_CHANNELS / 2u)))
        {
            source(at, at + seed);
            // a third of the sources stops on its way
            s_work[at].ends = ((random_next(&value) % 3u) == 0u) ? (random_next(&value) % FRAMES) : 0xffffffffu;
        }
        else if (kind == 1u)
        {
            late(at, (random_next(&value) % (LATE_MOST - 1u)) + 1u);
        }
        channel->level = -(embed_i32)(random_next(&value) % 3000u) * SYNTH_CENT;
        channel->pan = (embed_i32)(random_next(&value) % 2001u) - MIX_PAN_RIGHT;
        channel->turned = random_next(&value) % 2u;
        channel->muted = ((random_next(&value) % 9u) == 0u) ? 1u : 0u;
        feed(at, random_next(&value) % at, 0, 0u);
        feed(at, random_next(&value) % at, -(embed_i32)(random_next(&value) % 3000u) * SYNTH_CENT,
             random_next(&value) % 2u);
    }
}

static void random_checked(void)
{
    int threads = 1;
    int lengths = 1;
    embed_u32 loud = 0u;
    for (embed_u32 at = 0u; at < RANDOM_MIXES; at += 1u)
    {
        random_mix(at + 100u);
        threads = (mix_ready(&s_mix) == MIX_READY) && threads;
        check_whole(mix_played(&s_mix, s_again, FRAMES));
        random_mix(at + 100u);
        s_mix.workers = 4u;
        embed_u32 most = 0u;
        threads = ready_peak(&most) && threads;
        loud += (most != 0u) ? 1u : 0u;
        for (embed_u32 one = 0u; one < (FRAMES * MIX_SIDES); one += 1u)
        {
            threads = threads && (s_out[one] == s_again[one]);
        }
        random_mix(at + 100u);
        lengths = (mix_ready(&s_mix) == MIX_READY) && lengths;
        for (embed_u32 done = 0u; done < FRAMES;)
        {
            const embed_u32 wanted = (random_next(&s_random) % 1500u) + 1u;
            const embed_u32 run = (wanted < (FRAMES - done)) ? wanted : (FRAMES - done);
            check_whole(mix_played(&s_mix, s_out + (done * MIX_SIDES), run));
            done += run;
        }
        for (embed_u32 one = 0u; one < (FRAMES * MIX_SIDES); one += 1u)
        {
            lengths = lengths && (s_out[one] == s_again[one]);
        }
    }
    check_that(threads && (loud > (RANDOM_MIXES / 2u)), "random mixes are the same on one thread and on four");
    check_that(lengths, "random mixes are the same for calls of each length");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    routes_checked();
    delays_checked();
    keys_checked();
    levels_checked();
    switches_checked();
    random_checked();
    mix_ended(&s_mix);
    return check_ended();
}

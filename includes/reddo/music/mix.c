// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// mix.c: the order, the delays and the sums of the mixer (mix.h). The rank of a channel is above those of its feeds,
// and thus all channels of one rank can play at the same time. A channel reads the lines of its feeds and writes its
// own lines alone
#include "mix.h"

#include "../reddo2d/game_files.h"
#include "base/job_ring/job_workers.h"
#include "memoria_operor/memoria_operor.h"
#include "synth.h"

// the bits after the point of a gain, and those that a gain of synth_ratio has more
#define GAIN_BITS 20u
#define GAIN_LESS (SYNTH_ONE_BITS - GAIN_BITS)
#define GAIN_ONE (1LL << GAIN_BITS)
// The top of a sum, and that of a gain, which is 12 dB. The product of both stays inside 64 bits
#define SUM_TOP (1LL << 40u)
#define GAIN_TOP (GAIN_ONE * 4)
// the lines of a channel: before the fader and after it
#define LINE_AFTER 0u
#define LINE_BEFORE 1u
#define LINES 2u
// the places of the ring of the jobs, as a shift
#define JOBS_SHIFT 6u

// a channel as a job of the ring, with its ticket there. `whole` is 0 where the work found no cell
typedef struct
{
    Mix *mix;
    embed_u32 channel;
    embed_u32 ticket;
    int whole;
} MixJob;

static int channel_job(void *job);

static EmbedTicketRingSlot s_slots[1u << JOBS_SHIFT];
static JobWorkers s_workers = JOB_WORKERS_INIT(channel_job, s_slots, JOBS_SHIFT);

// the gain of the level `level`
static embed_i64 gain_of(embed_i32 level)
{
    if (level == MIX_SILENT)
    {
        return 0;
    }
    const embed_i64 gain = synth_ratio(level) >> GAIN_LESS;
    return (gain < GAIN_TOP) ? gain : GAIN_TOP;
}

// The rank of each channel, from the feeds into it. A channel in a circle has a rank above each other one of it, and
// thus the ranks go past the count of the channels
static embed_u32 ranks_put(Mix *mix)
{
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        mix->state[at].rank = 0u;
    }
    int moved = 1;
    while (moved)
    {
        moved = 0;
        for (embed_u32 at = 0u; at < mix->feeds; at += 1u)
        {
            const embed_u32 from = mix->state[mix->feed[at].from].rank;
            MixState *const to = &mix->state[mix->feed[at].to];
            if (to->rank <= from)
            {
                to->rank = from + 1u;
                moved = 1;
            }
            if (to->rank >= mix->channels)
            {
                return MIX_CIRCLE;
            }
        }
    }
    return MIX_READY;
}

// the channels in the order of their ranks, and the feeds in the order of the channels that they go to
static void order_put(Mix *mix)
{
    embed_u32 channels = 0u;
    for (embed_u32 rank = 0u; channels < mix->channels; rank += 1u)
    {
        for (embed_u32 at = 0u; at < mix->channels; at += 1u)
        {
            if (mix->state[at].rank == rank)
            {
                mix->order[channels] = at;
                channels += 1u;
            }
        }
    }
    embed_u32 feeds = 0u;
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        mix->state[at].feeds = feeds;
        mix->state[at].keyed = 0u;
        for (embed_u32 one = 0u; one < mix->feeds; one += 1u)
        {
            if (mix->feed[one].to == at)
            {
                mix->feed_order[feeds] = one;
                mix->state[at].keyed |= mix->feed[one].key;
                feeds += 1u;
            }
        }
        mix->state[at].feed_count = feeds - mix->state[at].feeds;
    }
}

// The frames that each feed waits for the latest one into its channel. `mask` has the longest wait of the feeds from a
// channel
static void waits_put(Mix *mix)
{
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        mix->state[at].arrives = 0u;
        mix->state[at].mask = 0u;
    }
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        const embed_u32 channel = mix->order[at];
        MixState *const state = &mix->state[channel];
        for (embed_u32 one = 0u; one < state->feed_count; one += 1u)
        {
            const embed_u32 from = mix->feed[mix->feed_order[state->feeds + one]].from;
            const embed_u32 leaves = mix->state[from].arrives + mix->channel[from].late;
            state->arrives = (leaves > state->arrives) ? leaves : state->arrives;
        }
        for (embed_u32 one = 0u; one < state->feed_count; one += 1u)
        {
            const embed_u32 feed = mix->feed_order[state->feeds + one];
            const embed_u32 from = mix->feed[feed].from;
            const embed_u32 wait = state->arrives - (mix->state[from].arrives + mix->channel[from].late);
            mix->wait[feed] = wait;
            mix->state[from].mask = (wait > mix->state[from].mask) ? wait : mix->state[from].mask;
        }
    }
    mix->late = mix->state[MIX_MASTER].arrives + mix->channel[MIX_MASTER].late;
}

// the lines of each channel, silent, in one cell
static embed_u32 lines_made(Mix *mix)
{
    embed_u64 frames = 0ULL;
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        MixState *const state = &mix->state[at];
        embed_u32 length = MIX_BLOCK;
        while (length < (state->mask + MIX_BLOCK))
        {
            length *= 2u;
        }
        state->mask = length - 1u;
        frames += length;
    }
    const embed_u64 bytes = frames * LINES * MIX_SIDES * EMBED_SIZEOF(embed_i64);
    mix->lines = (embed_i64 *)g_platform_guard->persistent_buf_alloc(bytes, g_game_owner);
    if (mix->lines == EMBED_NULL)
    {
        return MIX_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = mix->lines, .val = 0, .bytes = bytes);
    embed_i64 *next = mix->lines;
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        MixState *const state = &mix->state[at];
        for (embed_u32 line = 0u; line < LINES; line += 1u)
        {
            for (embed_u32 side = 0u; side < MIX_SIDES; side += 1u)
            {
                state->line[line][side] = next;
                next += (embed_u64)state->mask + 1ULL;
            }
        }
        // a silent line is as one that was silent for its whole length
        state->quiet = (embed_u64)state->mask + 1ULL;
    }
    return MIX_READY;
}

// Whether each feed plays. Where a channel has its solo on, the sound that goes through that channel plays alone. Such
// a feed leaves a channel that the solo comes to, or it goes to a channel whose sound comes to the solo
static void heard_put(Mix *mix)
{
    embed_u32 solos = 0u;
    embed_u32 after[MIX_CHANNELS];
    embed_u32 before[MIX_CHANNELS];
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        after[at] = mix->channel[at].soloed;
        before[at] = mix->channel[at].soloed;
        solos |= mix->channel[at].soloed;
    }
    for (embed_u32 at = 0u; (solos != 0u) && (at < mix->channels); at += 1u)
    {
        const embed_u32 channel = mix->order[at];
        const MixState *const state = &mix->state[channel];
        for (embed_u32 one = 0u; one < state->feed_count; one += 1u)
        {
            const MixFeed *const feed = &mix->feed[mix->feed_order[state->feeds + one]];
            after[channel] |= (feed->key == 0u) ? after[feed->from] : 0u;
        }
    }
    for (embed_u32 at = mix->channels; (solos != 0u) && (at != 0u); at -= 1u)
    {
        const embed_u32 channel = mix->order[at - 1u];
        const MixState *const state = &mix->state[channel];
        for (embed_u32 one = 0u; one < state->feed_count; one += 1u)
        {
            const MixFeed *const feed = &mix->feed[mix->feed_order[state->feeds + one]];
            before[feed->from] |= before[channel] | ((feed->key != 0u) ? after[channel] : 0u);
        }
    }
    for (embed_u32 at = 0u; at < mix->feeds; at += 1u)
    {
        const MixFeed *const feed = &mix->feed[at];
        const embed_u32 from = (feed->key == 0u) ? after[feed->from] : after[feed->to];
        mix->feed_heard[at] = ((solos == 0u) || ((from | before[feed->to]) != 0u)) ? 1u : 0u;
    }
}

// the gain of the feed `feed`
static embed_i64 feed_now(const Mix *mix, embed_u32 feed)
{
    return (mix->feed_heard[feed] != 0u) ? gain_of(mix->feed[feed].level) : 0;
}

// the gain of `channel` for the line `line` and the side `side`
static embed_i64 gain_now(const Mix *mix, embed_u32 channel, embed_u32 line, embed_u32 side)
{
    const MixChannel *const at = &mix->channel[channel];
    if (at->muted != 0u)
    {
        return 0;
    }
    const embed_i64 sign = (at->turned != 0u) ? -1 : 1;
    if (line == LINE_BEFORE)
    {
        return GAIN_ONE * sign;
    }
    // the way of the pan to the other side
    const embed_i32 way = (side == 0u) ? at->pan : -at->pan;
    const embed_i32 away = (way < 0) ? 0 : ((way > MIX_PAN_RIGHT) ? MIX_PAN_RIGHT : way);
    return gain_of(at->level) * sign * (MIX_PAN_RIGHT - away) / MIX_PAN_RIGHT;
}

embed_u32 mix_ready(Mix *mix)
{
    mix_ended(mix);
    if ((mix->channels == 0u) || (mix->channels > MIX_CHANNELS) || (mix->feeds > MIX_FEEDS))
    {
        return MIX_NO_CHANNEL;
    }
    for (embed_u32 at = 0u; at < mix->feeds; at += 1u)
    {
        if ((mix->feed[at].from >= mix->channels) || (mix->feed[at].to >= mix->channels))
        {
            return MIX_NO_CHANNEL;
        }
    }
    if (ranks_put(mix) != MIX_READY)
    {
        return MIX_CIRCLE;
    }
    order_put(mix);
    waits_put(mix);
    const embed_u32 made = lines_made(mix);
    if (made != MIX_READY)
    {
        return made;
    }
    mix->at = 0ULL;
    heard_put(mix);
    for (embed_u32 at = 0u; at < mix->channels; at += 1u)
    {
        for (embed_u32 line = 0u; line < LINES; line += 1u)
        {
            mix->state[at].gain[line][0] = gain_now(mix, at, line, 0u);
            mix->state[at].gain[line][1] = gain_now(mix, at, line, 1u);
        }
    }
    for (embed_u32 at = 0u; at < mix->feeds; at += 1u)
    {
        mix->feed_gain[at] = feed_now(mix, at);
    }
    return MIX_READY;
}

// `value` by the gain `gain`, to the nearest sample
static embed_i64 scaled(embed_i64 value, embed_i64 gain)
{
    return ((value * gain) + (GAIN_ONE / 2)) >> GAIN_BITS;
}

// The gain at the frame `at` of `count` on the way from `from` to `to`
static embed_i64 gain_at(embed_i64 from, embed_i64 to, embed_u32 at, embed_u32 count)
{
    return (from == to) ? to : (from + (((to - from) * ((embed_i64)at + 1)) / (embed_i64)count));
}

static embed_i64 topped(embed_i64 value)
{
    return (value > SUM_TOP) ? SUM_TOP : ((value < -SUM_TOP) ? -SUM_TOP : value);
}

// The feed `feed` onto the sums `sum` of its channel. The answer is 0 where it is silent
static int feed_added(Mix *mix, embed_u32 feed, embed_i64 sum[MIX_SIDES][MIX_BLOCK])
{
    const MixFeed *const one = &mix->feed[feed];
    const MixState *const from = &mix->state[one->from];
    const embed_i64 begins = mix->feed_gain[feed];
    const embed_i64 ends = feed_now(mix, feed);
    mix->feed_gain[feed] = ends;
    if (((begins | ends) == 0) || (from->quiet >= ((embed_u64)mix->wait[feed] + mix->count)))
    {
        return 0;
    }
    // the place counts on without an end, and the mask takes what is inside the line
    const embed_u64 place = mix->at - mix->wait[feed];
    for (embed_u32 side = 0u; side < MIX_SIDES; side += 1u)
    {
        const embed_i64 *const line = from->line[(one->before != 0u) ? LINE_BEFORE : LINE_AFTER][side];
        for (embed_u32 at = 0u; at < mix->count; at += 1u)
        {
            sum[side][at] += scaled(line[(place + at) & from->mask], gain_at(begins, ends, at, mix->count));
        }
    }
    return 1;
}

// The next frames of `channel`, from its feeds through its work into its lines. The sums are in a cell of the temporary
// tier, where each thread has its own region. The answer is 0 where it has no cell
static int channel_played(Mix *mix, embed_u32 channel)
{
    const MixChannel *const at = &mix->channel[channel];
    MixState *const state = &mix->state[channel];
    const embed_u32 inputs = (state->keyed != 0u) ? MIX_INPUTS : MIX_SIDES;
    const embed_word bytes = (embed_word)inputs * MIX_BLOCK * EMBED_SIZEOF(embed_i64);
    embed_i64(*const sum)[MIX_BLOCK] =
        (embed_i64(*)[MIX_BLOCK])g_platform_guard->temporary_buf_alloc(bytes, g_game_owner);
    if (sum == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = sum, .val = 0, .bytes = bytes);
    int sounds = 0;
    for (embed_u32 one = 0u; one < state->feed_count; one += 1u)
    {
        const embed_u32 feed = mix->feed_order[state->feeds + one];
        const int key = mix->feed[feed].key != 0u;
        // the sound of a key is none of the channel
        sounds = (feed_added(mix, feed, key ? (sum + MIX_KEY) : sum) && !key) || sounds;
    }
    if (at->work != EMBED_NULL)
    {
        const embed_u32 key = (state->keyed != 0u) ? MIX_KEY : 0u;
        embed_i64 *const side[MIX_INPUTS] = {sum[0], sum[1], sum[key], sum[key + 1u]};
        sounds = at->work(at->context, side, mix->count, sounds) || sounds;
    }
    // a line that is silent in its whole length needs no more zeros
    const int written = sounds || (state->quiet <= state->mask);
    state->quiet = sounds ? 0ULL : (state->quiet + mix->count);
    for (embed_u32 line = 0u; line < LINES; line += 1u)
    {
        for (embed_u32 side = 0u; side < MIX_SIDES; side += 1u)
        {
            const embed_i64 begins = state->gain[line][side];
            const embed_i64 ends = gain_now(mix, channel, line, side);
            state->gain[line][side] = ends;
            embed_i64 *const out = state->line[line][side];
            for (embed_u32 one = 0u; written && (one < mix->count); one += 1u)
            {
                // the feeds scale the line again, and thus it stays below the top too
                const embed_i64 value = scaled(topped(sum[side][one]), gain_at(begins, ends, one, mix->count));
                out[(mix->at + one) & state->mask] = topped(value);
            }
        }
    }
    g_platform_guard->buf_release(sum, g_game_owner);
    return 1;
}

static int channel_job(void *job)
{
    MixJob *const one = (MixJob *)job;
    one->whole = channel_played(one->mix, one->channel);
    return 1;
}

// The channels from the place `from` of the order up to `end`, which have one rank. Each of them is a job of the ring,
// or it plays on the thread of the call where `workers` is 0
static int rank_played(Mix *mix, embed_u32 from, embed_u32 end, embed_u32 workers, MixJob *jobs)
{
    const int shared = (workers != 0u) && ((end - from) > 1u);
    for (embed_u32 at = from; at < end; at += 1u)
    {
        jobs[at] = (MixJob){.mix = mix, .channel = mix->order[at]};
        if (shared)
        {
            jobs[at].ticket = job_workers_push(&s_workers, &jobs[at]);
        }
        else
        {
            (void)channel_job(&jobs[at]);
        }
    }
    int whole = 1;
    for (embed_u32 at = from; at < end; at += 1u)
    {
        if (shared)
        {
            job_workers_waited(&s_workers, jobs[at].ticket);
        }
        whole = whole && jobs[at].whole;
    }
    return whole;
}

// the next `mix->count` frames of each channel
static int block_played(Mix *mix, embed_u32 workers, MixJob *jobs)
{
    heard_put(mix);
    int whole = 1;
    embed_u32 from = 0u;
    while (from < mix->channels)
    {
        embed_u32 end = from + 1u;
        while ((end < mix->channels) && (mix->state[mix->order[end]].rank == mix->state[mix->order[from]].rank))
        {
            end += 1u;
        }
        whole = rank_played(mix, from, end, workers, jobs) && whole;
        from = end;
    }
    return whole;
}

// the block of the master into `out`
static void master_put(const Mix *mix, embed_i32 *out)
{
    const MixState *const master = &mix->state[MIX_MASTER];
    for (embed_u32 at = 0u; at < mix->count; at += 1u)
    {
        for (embed_u32 side = 0u; side < MIX_SIDES; side += 1u)
        {
            const embed_i64 value = master->line[LINE_AFTER][side][(mix->at + at) & master->mask];
            const embed_i64 whole = (value + (1LL << (MIX_FINER_BITS - 1u))) >> MIX_FINER_BITS;
            // a sample goes past the top of 24 bits, and it stays inside 32 bits
            const embed_i64 low = (whole < -0x7fffffffLL) ? -0x7fffffffLL : whole;
            out[(at * MIX_SIDES) + side] = (embed_i32)((low > 0x7fffffffLL) ? 0x7fffffffLL : low);
        }
    }
}

embed_u32 mix_played(Mix *mix, embed_i32 *out, embed_u32 count)
{
    MixJob *const jobs =
        (MixJob *)g_platform_guard->temporary_buf_alloc((embed_word)mix->channels * EMBED_SIZEOF(MixJob), g_game_owner);
    if (jobs == EMBED_NULL)
    {
        return MIX_NO_CELL;
    }
    const embed_u32 workers = (mix->workers > 1u) ? job_workers_started(&s_workers, mix->workers) : 0u;
    int whole = 1;
    for (embed_u32 done = 0u; done < count; done += mix->count)
    {
        mix->count = ((count - done) < MIX_BLOCK) ? (count - done) : MIX_BLOCK;
        whole = block_played(mix, workers, jobs) && whole;
        master_put(mix, out + ((embed_u64)done * MIX_SIDES));
        mix->at += mix->count;
    }
    g_platform_guard->buf_release(jobs, g_game_owner);
    return whole ? MIX_READY : MIX_NO_CELL;
}

embed_u32 mix_peak(const embed_i32 *samples, embed_u64 count)
{
    embed_u32 peak = 0u;
    for (embed_u64 at = 0ULL; at < count; at += 1ULL)
    {
        const embed_i32 value = samples[at];
        // no sample is the least number of 32 bits, as the sum of all voices is far below it
        const embed_u32 size = (embed_u32)((value < 0) ? -value : value);
        peak = (size > peak) ? size : peak;
    }
    return peak;
}

void mix_ended(Mix *mix)
{
    if (mix->lines != EMBED_NULL)
    {
        g_platform_guard->buf_release(mix->lines, g_game_owner);
        mix->lines = EMBED_NULL;
    }
}

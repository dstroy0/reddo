// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// mix.h: the mixer of the music studio. It has channels, and feeds that take the sound of one channel into another one.
// A track, a group, an effect and the master are channels alike. The output of a track is a feed, and so is a send.
//
// A channel takes the sum of its feeds, and its own work then changes that sum in place. Work that answers late holds
// its channel back. The mixer delays each feed to the latest one of the same channel, and thus all of them meet at the
// same time. A feed can not close a circle.
//
// The work is in whole numbers alone. The same mix gives the same samples for each count of workers and for each length
// of a call (mix.c)
#ifndef REDDO_MIX_H
#define REDDO_MIX_H
#include "embed_types.h"

// the most channels and feeds of a mix, and the most frames of one call of the work of a channel
#define MIX_CHANNELS 256u
#define MIX_FEEDS 2048u
#define MIX_BLOCK 512u
#define MIX_SIDES 2u
// The sides that the work of a channel gets: those of its sound, and from MIX_KEY on those of its key
#define MIX_KEY 2u
#define MIX_INPUTS 4u
// the channel whose sound is that of the mix
#define MIX_MASTER 0u

// A sample at the full level is 2^31, which is 8 bits finer than a file of 24 bits. A sum stays 54 dB above that level
// at most
#define MIX_FINER_BITS 8u
// a level that is silent, in cents as those of synth_ratio (synth.h), and the pan at the right side. The left is below
// 0
#define MIX_SILENT (-0x7fffffff)
#define MIX_PAN_RIGHT 1000

// the answers of mix_ready: the mix can play, a feed names no channel, the feeds close a circle, or the pool has no
// cell
#define MIX_READY 0u
#define MIX_NO_CHANNEL 1u
#define MIX_CIRCLE 2u
#define MIX_NO_CELL 3u

// The work of a channel on the `count` frames of its two sides. They have the sum of its feeds, and a source adds its
// own sound to them. The answer is 0 where the frames came in silent and go out silent.
//
// The two sides from MIX_KEY on have the sum of the feeds into the key. With no such feed, they are those of the sound
// itself. The work reads them alone
typedef int (*MixWork)(void *context, embed_i64 *const side[MIX_INPUTS], embed_u32 count, int sounds);

// A channel: its work, or EMBED_NULL for none, and the frames by which that work answers late. A level of 1200 *
// SYNTH_CENT is 6.02 dB. The pan takes the far side away and leaves the near one as it is. `turned` is 1 for a sound
// with its sign turned. Where a channel has its solo on, what goes through that channel plays alone.
//
// The level, the pan and the switches can change between two calls. The next call then goes to them without a step, in
// its first MIX_BLOCK frames. After a change of `late`, the mix needs mix_ready again
typedef struct
{
    MixWork work;
    void *context;
    embed_u32 late;
    embed_i32 level;
    embed_i32 pan;
    embed_u32 muted;
    embed_u32 soloed;
    embed_u32 turned;
} MixChannel;

// A feed from a channel into another one at a level. `before` is 1 for a feed from before the fader and the pan. `key`
// is 1 for a feed into the key of the other channel, which the work there listens to. A key has no part in a solo, and
// it plays for each channel that a solo leaves on
typedef struct
{
    embed_u32 from;
    embed_u32 to;
    embed_i32 level;
    embed_u32 before;
    embed_u32 key;
} MixFeed;

// What the mixer keeps of a channel. `line` has its last frames before and after the fader, for the feeds that wait.
// `mask` is the frames of a line less one. `keyed` is 1 where a feed goes into its key.
//
// `gain` is where the last call ended. `quiet` counts the silent frames up to now. `feeds` is the place of its first
// feed in the order of the mix, and `rank` is above that of each channel before it
typedef struct
{
    embed_i64 *line[2][MIX_SIDES];
    embed_u32 mask;
    embed_u32 keyed;
    embed_u32 rank;
    embed_u32 feeds;
    embed_u32 feed_count;
    embed_u32 arrives;
    embed_i64 gain[2][MIX_SIDES];
    embed_u64 quiet;
} MixState;

// A mix, all zeros at first: the channels and the feeds, which the caller writes. `workers` is the count of the threads
// that share the channels, and 0 or 1 is the thread of the caller alone.
//
// The rest is the mixer's. `late` is how late the whole mix is, in frames. A render leaves those frames out at its
// start
typedef struct
{
    MixChannel channel[MIX_CHANNELS];
    MixFeed feed[MIX_FEEDS];
    embed_u32 channels;
    embed_u32 feeds;
    embed_u32 workers;
    embed_u32 late;
    MixState state[MIX_CHANNELS];
    embed_u32 order[MIX_CHANNELS];
    embed_u32 feed_order[MIX_FEEDS];
    embed_u32 wait[MIX_FEEDS];
    embed_u32 feed_heard[MIX_FEEDS];
    embed_i64 feed_gain[MIX_FEEDS];
    embed_i64 *lines;
    embed_u64 at;
    embed_u32 count;
} Mix;

// `mix` with its order, its delays and silent lines, from the channels and the feeds that the caller wrote. The answer
// is a MIX_*
embed_u32 mix_ready(Mix *mix);
// The next `count` frames of the master into `out`, the left and then the right sample of each, as synth_played gives
// them. The answer is MIX_READY, or MIX_NO_CELL where the temporary tier has no cell for the work of the call
embed_u32 mix_played(Mix *mix, embed_i32 *out, embed_u32 count);
// the largest of the `count` samples at `samples`, with no sign
embed_u32 mix_peak(const embed_i32 *samples, embed_u64 count);
// the lines of `mix` back to the pool
void mix_ended(Mix *mix);

#endif

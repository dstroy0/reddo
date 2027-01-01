// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play.h: a project (project.h) played on the device of the system (audio_device.h). One thread plays the project ahead
// into a ring of MMgr, and the thread of the device takes the frames from it. Thus a slow moment of the project makes
// no gap as long as the ring has frames (play.c).
//
// A project with a live instrument has no ring. The output asks for frames, and the thread of the device plays them at
// once, from the messages that arrived up to then. Its channels and its voices are jobs, and the workers of their rings
// share them. Thus a key sounds soon after it goes down, and no second thread has to wake in time
#ifndef REDDO_PLAY_H
#define REDDO_PLAY_H
#include "click.h"
#include "memoria_anularis/memoria_anularis.h"
#include "reddo/audio/audio_device.h"
#include "render.h"
#include "take.h"

// The frames of a segment of the ring, and its segments, which are 170 ms of sound
#define PLAY_FRAMES MIX_BLOCK
#define PLAY_SEGMENTS 16u
// the frames between two looks at the messages of a live instrument, which are near 3 ms
#define PLAY_LIVE_FRAMES 128u

// The turns that wait for a play at most. Then what a turn changes: a level, a pan, a mute or a solo of a channel. The
// next two are a key of the live instruments and the song of an instrument. The last one is the metronome in the song
#define PLAY_TURNS 256u
#define PLAY_TURN_LEVEL 0u
#define PLAY_TURN_PAN 1u
#define PLAY_TURN_MUTE 2u
#define PLAY_TURN_SOLO 3u
#define PLAY_TURN_KEY 4u
#define PLAY_TURN_SONG 5u
#define PLAY_TURN_CLICK 6u

// the keys that wait for the thread that looks at them, at most
#define PLAY_KEYS 1024u

// A turn: what it changes, the channel of the mix, and the new value as MixChannel has it. A key has the status of its
// message in `channel`, and then its two data bytes. A song has `song`, which the play marks as taken. The ring has
// segments of a power of two
typedef struct
{
    _Alignas(32) embed_u32 what;
    embed_u32 channel;
    embed_i32 value;
    embed_i32 second;
    TrackSong *song;
} PlayTurn;

// A play, with `frames` frames in a segment. `midi` is the device that gives the messages, or EMBED_NULL. The thread
// that plays the project has `made`, the frames up to now, `quiet`, the silent ones at the end, and `answer`, a
// PROJECT_*. `busy` is the time that it took for them, and `longest` that of its slowest segment, both in nanoseconds.
// `ended` is 1 when the last frame is in the ring.
//
// The thread of the device has `taken`, the frames that it took from the front segment, and `noise`, the state of the
// noise of its last bit. `after` counts the frames that it gave after the last one. `gaps` counts the frames that came
// too late, and `clipped` the samples past the top of the output.
//
// `turns` has the turns that one thread gives while the play goes on. The thread that plays the project takes them.
// `keys` has the messages of the keys that the play took, each with the frame of `made` where its sound begins. The
// thread that gives the turns takes them (play_heard). `missed` counts those that found no room.
//
// `click` is the metronome, silent until click_begun. The song of a live play rests up to the end of its `lead`
typedef struct
{
    mmgr_ring ring;
    mmgr_ring turns;
    _Alignas(64) PlayTurn turn[PLAY_TURNS];
    mmgr_ring keys;
    _Alignas(64) TakeKey key[PLAY_KEYS];
    embed_atomic_u32 missed;
    MusicClick click;
    MusicProject *project;
    MidiDevice *midi;
    embed_u8 *cells;
    embed_u32 frames;
    embed_u64 made;
    embed_u64 quiet;
    embed_u64 busy;
    embed_u64 longest;
    embed_u32 answer;
    embed_atomic_u32 ended;
    embed_atomic_u32 after;
    embed_u32 taken;
    embed_u32 noise;
    embed_u64 gaps;
    embed_u64 clipped;
} MusicPlay;

// A play of `project`, which read, from its start, with the messages of `midi` or EMBED_NULL. The answer is a PROJECT_*
embed_u32 play_begun(MusicPlay *play, MusicProject *project, MidiDevice *midi);
// `turn` given to the play, for its next frames. The answer is 0 where PLAY_TURNS of them wait already
int play_turned(MusicPlay *play, const PlayTurn *turn);
// the next key that the play took into `key_out`, or 0 for none
int play_heard(MusicPlay *play, TakeKey *key_out);
// the turn `turn` into `project`, with no play that goes on
void play_turn_put(MusicProject *project, const PlayTurn *turn);
// Each free segment of the ring filled with the next frames of the project. Nothing goes in after its end, and a
// project with a live instrument has none
void play_filled(MusicPlay *play);
// The next `count` frames of the play at `context` into `out`, as an AudioSource. Samples of 16 bits get dither, and
// wide ones have all 24 bits of the mix. It takes no lock and no memory
void play_given(void *context, void *out, unsigned int count, unsigned int bits);
void play_ended(MusicPlay *play);

// The sound of `project` on the output of `render`, up to its end or to music_stopped. The answer is a PROJECT_* or a
// RENDER_*
embed_u32 music_played(MusicRender *render, MusicProject *project);

#endif

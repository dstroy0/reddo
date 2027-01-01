// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play.h: a project (project.h) played on the device of the system (audio_device.h). One thread plays the project ahead
// into a ring of MMgr, and the thread of the device takes the frames from it. Thus a slow moment of the project makes
// no gap as long as the ring has frames (play.c)
#ifndef REDDO_PLAY_H
#define REDDO_PLAY_H
#include "memoria_anularis/memoria_anularis.h"
#include "reddo/audio/audio_device.h"
#include "render.h"

// The frames of a segment of the ring, and its segments, which are 170 ms of sound
#define PLAY_FRAMES MIX_BLOCK
#define PLAY_SEGMENTS 16u

// A play. The thread that plays the project has `made`, the frames up to now, `quiet`, the silent ones at the end, and
// `answer`, a PROJECT_*. `ended` is 1 when the last frame is in the ring.
//
// The thread of the device has `taken`, the frames that it took from the front segment, and `noise`, the state of the
// noise of its last bit. `after` counts the frames that it gave after the last one. `gaps` counts the frames that came
// too late, and `clipped` the samples past the top of the output
typedef struct
{
    mmgr_ring ring;
    MusicProject *project;
    embed_u8 *cells;
    embed_u64 made;
    embed_u64 quiet;
    embed_u32 answer;
    embed_atomic_u32 ended;
    embed_atomic_u32 after;
    embed_u32 taken;
    embed_u32 noise;
    embed_u64 gaps;
    embed_u64 clipped;
} MusicPlay;

// a play of `project`, which read, from its start. The answer is a PROJECT_*
embed_u32 play_begun(MusicPlay *play, MusicProject *project);
// each free segment of the ring filled with the next frames of the project. Nothing goes in after its end
void play_filled(MusicPlay *play);
// The next `count` frames of the play at `context` into `out`, as an AudioSource. It takes no lock and no memory
void play_given(void *context, embed_i16 *out, unsigned int count);
void play_ended(MusicPlay *play);

// The sound of `project` on the output of `render`, up to its end. The answer is a PROJECT_*, RENDER_NO_OUTPUT or
// RENDER_OUTPUT_LOST
embed_u32 music_played(MusicRender *render, MusicProject *project);

#endif

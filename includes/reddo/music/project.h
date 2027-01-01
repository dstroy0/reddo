// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// project.h: a project of the music studio, a text that gives the channels of a mix (mix.h) and what they play
// (track.h). Its first line is `project 1`, and then each line is one statement. The words are those of the ruleset
// music.rrs, and the manual has them all (docs/music/index.md).
//
// The play of a project and its render are the same calls, and they give the same samples (project.c)
#ifndef REDDO_PROJECT_H
#define REDDO_PROJECT_H
#include "mix.h"
#include "track.h"

// the sound sets of a project at most
#define PROJECT_SETS 16u

// After its last track a project goes on until PROJECT_QUIET_FRAMES frames are silent, and PROJECT_TAIL_FRAMES frames
// at most. A silent frame stays below PROJECT_QUIET_PEAK, near -96 dB
#define PROJECT_TAIL_FRAMES (12u * SYNTH_RATE)
#define PROJECT_QUIET_FRAMES (SYNTH_RATE / 4u)
#define PROJECT_QUIET_PEAK 128u

// A project: its mix, and the track of each channel. `kind` is TRACK_NONE for a channel that it does not have, and
// `out` is the feed of the output of a channel. Then come the sound sets.
//
// A refusal has the path of its file and the line there, 0 for none. `live` counts the instruments that a MIDI port
// plays
typedef struct
{
    Mix mix;
    embed_u32 kind[MIX_CHANNELS];
    embed_u32 out[MIX_CHANNELS];
    MusicTrack *track[MIX_CHANNELS];
    ToneSet *set[PROJECT_SETS];
    char refused[MUSIC_PATH_BYTES];
    embed_u32 line;
    embed_u32 live;
    embed_u32 keyed;
} MusicProject;

// The project at `path` into `project`, which can play then. The answer is a PROJECT_*, and the caller ends the project
// after a refusal too
embed_u32 project_read(MusicProject *project, const char *path);
// the project with one instrument alone, for the song at `song` and the sound set at `sounds`
embed_u32 project_plain(MusicProject *project, const char *song, const char *sounds);
// the project with one instrument that a MIDI port plays, with the sound set at `sounds`
embed_u32 project_live(MusicProject *project, const char *sounds);
// the message `message` of a MIDI port into each live instrument, between two calls of project_played
void project_message(MusicProject *project, const MidiMessage *message);
// the wait for the recordings that the live instruments need now
void project_arrived(MusicProject *project);
// The start of `project`: the frames by which its late work holds it back go away. The answer is that of project_played
embed_u32 project_started(MusicProject *project);
// `project` at the frame `frame` of the song, and silent. project_started comes next
embed_u32 project_located(MusicProject *project, embed_u64 frame);
// The song of `project` stays at its place, where `rests` is 1, or goes on. Keys still sound
void project_rested(MusicProject *project, embed_u32 rests);
// Each track goes around in `cycle` from now on, or through the whole song for one of zeros. The place of the project
// is before its end
void project_cycled(MusicProject *project, const MusicCycle *cycle);
// The instrument on the channel `channel` takes the messages of a MIDI port, next to the live instruments of the
// project. It takes those of each channel of MIDI as its own, as a keyboard has one channel for each instrument.
// MIX_MASTER is for none
void project_keyed(MusicProject *project, embed_u32 channel);
// The next `count` frames of `project` into `out`, as mix_played gives them. The answer is PROJECT_READ or
// PROJECT_NO_CELL
embed_u32 project_played(MusicProject *project, embed_i32 *out, embed_u32 count);
// the frames up to the end of the last track
embed_u64 project_end(const MusicProject *project);
// each cell of `project` given back
void project_ended(MusicProject *project);

#endif

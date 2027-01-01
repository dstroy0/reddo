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

// A project: its mix, and the track of each channel. `kind` is TRACK_NONE for a channel that it does not have, and
// `out` is the feed of the output of a channel. Then come the sound sets.
//
// A refusal has the path of its file and the line there, 0 for none
typedef struct
{
    Mix mix;
    embed_u32 kind[MIX_CHANNELS];
    embed_u32 out[MIX_CHANNELS];
    MusicTrack *track[MIX_CHANNELS];
    ToneSet *set[PROJECT_SETS];
    char refused[MUSIC_PATH_BYTES];
    embed_u32 line;
} MusicProject;

// The project at `path` into `project`, which can play then. The answer is a PROJECT_*, and the caller ends the project
// after a refusal too
embed_u32 project_read(MusicProject *project, const char *path);
// the project with one instrument alone, for the song at `song` and the sound set at `sounds`
embed_u32 project_plain(MusicProject *project, const char *song, const char *sounds);
// The next `count` frames of `project` into `out`, as mix_played gives them. The answer is PROJECT_READ or
// PROJECT_NO_CELL
embed_u32 project_played(MusicProject *project, embed_i32 *out, embed_u32 count);
// the frames up to the end of the last track
embed_u64 project_end(const MusicProject *project);
// each cell of `project` given back
void project_ended(MusicProject *project);

#endif

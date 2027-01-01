// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// render.h: a project (project.h) played into a WAV file of 24 bits at 48000 Hz in stereo. A MIDI file with a sound set
// (tones.h) renders too, as a project with one instrument. The same files give the same bytes on each system, and the
// samples are those of the play.
//
// A sound that goes past the top of 24 bits comes down as a whole, and thus no sample loses its peak (render.c)
#ifndef REDDO_RENDER_H
#define REDDO_RENDER_H
#include "project.h"

// The answers past those of a project: the file does not write, no output of the system plays, or the output ended
// before the project. PROJECT_READ is the file that is there, or the project that played to its end
#define RENDER_UNWRITTEN PROJECT_ANSWERS
#define RENDER_NO_OUTPUT (PROJECT_ANSWERS + 1u)
#define RENDER_OUTPUT_LOST (PROJECT_ANSWERS + 2u)
// the system has no MIDI, or it has no port of that name
#define RENDER_NO_MIDI (PROJECT_ANSWERS + 3u)
#define RENDER_NO_PORT (PROJECT_ANSWERS + 4u)
#define RENDER_ANSWERS (PROJECT_ANSWERS + 5u)

// A render: the path of the project, or EMBED_NULL with those of the song and of the sound set. A sound set with no
// song is an instrument that a MIDI port plays. `port` is the id or the name of that port, or EMBED_NULL. Then the path
// of the WAV file, or EMBED_NULL for a play on the output of the system. After it, the path and the line of the text
// that refused, with the line 0 for none.
//
// Then the frames of the file and the largest sample before the sound came down, where 2^23 is the top. `absent` is
// that of all modules, and `other_port` counts the events of a port past the first.
//
// A play has `gaps`, the frames that came too late, and `clipped`, the samples past the top of the output. `empty`
// counts the times that the output ran out of frames.
//
// `load` is the time that the sound took in percent of its length, and `load_most` is that of its slowest part. From
// 100 on, a part takes longer than its own sound, and the frames ahead of it have to cover that
typedef struct
{
    const char *project;
    const char *song;
    const char *sounds;
    const char *port;
    const char *out;
    char refused[MUSIC_PATH_BYTES];
    embed_u32 line;
    embed_u64 frames;
    embed_u32 peak;
    embed_u64 absent[2][SYNTH_ABSENT_WORDS];
    embed_u32 other_port;
    embed_u64 gaps;
    embed_u32 empty;
    embed_u64 clipped;
    embed_u32 load;
    embed_u32 load_most;
} MusicRender;

// the sound of `render` into its WAV file or on the output. The answer is a PROJECT_* or a RENDER_*
embed_u32 music_rendered(MusicRender *render);
// The song of `render` to its MIDI port, at the times of the song. The answer is a PROJECT_* or a RENDER_*
embed_u32 music_sent(MusicRender *render);
// The end of a play, and of a song that goes to a port. The handler of a signal can make this call. music_stops is 1
// from then on
void music_stopped(void);
int music_stops(void);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// render.h: a MIDI file played through the module (synth.h) into a WAV file of 24 bits at 48000 Hz in stereo. The
// sounds come from a sound set (tones.h). The same song and the same set give the same bytes on each system.
//
// A song whose sum goes past the top of 24 bits comes down as a whole, and thus no sample loses its peak (render.c)
#ifndef REDDO_RENDER_H
#define REDDO_RENDER_H
#include "synth.h"

// The answers. The file is there, or the song does not read, or it is no MIDI file that reads whole. Then a sound set
// or an SFZ file that does not read, and a recording that does not. Last, a pool with no cell for the song, and a file
// that does not write
#define RENDER_DONE 0u
#define RENDER_SONG_UNREAD 1u
#define RENDER_SONG 2u
#define RENDER_SOUNDS 3u
#define RENDER_RECORDING 4u
#define RENDER_NO_CELL 5u
#define RENDER_UNWRITTEN 6u

// A render: the paths of the song, of the sound set and of the WAV file. After it, the path and the line of the text
// that refused, with the line 0 for none. Then the frames of the file and the largest sample before the song came down,
// where 2^23 is the top. `absent` is that of the module, and `other_port` counts the events of a port past the first
typedef struct
{
    const char *song;
    const char *sounds;
    const char *out;
    char refused[TONE_PATH_BYTES];
    embed_u32 line;
    embed_u64 frames;
    embed_u32 peak;
    embed_u64 absent[2][SYNTH_ABSENT_WORDS];
    embed_u32 other_port;
} MusicRender;

// the song of `render` into its WAV file. The answer is a RENDER_*
embed_u32 music_rendered(MusicRender *render);

#endif

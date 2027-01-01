// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// track.h: what a channel of a project plays, as the work of a channel of the mixer (mix.h). An instrument plays a MIDI
// file through a module of its own (synth.h). An audio track plays a recording from a frame of the song on. An effect
// is the reverb or the chorus of a module, and it gives its own sound alone. A compressor takes what comes in down.
//
// Each of them gives the same samples for calls of each length. The module looks at its controllers between two of its
// blocks. Thus an instrument makes whole blocks ahead and keeps the rest for the next call (track.c)
#ifndef REDDO_TRACK_H
#define REDDO_TRACK_H
#include "../audio/midi_device.h"
#include "dynamics.h"
#include "midi.h"
#include "mix.h"
#include "synth.h"
#include "tempo.h"

// The answers of the read of a project and of its tracks, which go on from those of a file (music_files.h). A song that
// is no whole MIDI file, a sound set that does not read, and a recording that does not read. Then a recording at
// another rate than that of the song, and feeds that close a circle
#define PROJECT_READ MUSIC_FILE_READ
#define PROJECT_UNREAD MUSIC_FILE_UNREAD
#define PROJECT_LINE MUSIC_FILE_LINE
#define PROJECT_NO_CELL MUSIC_FILE_NO_CELL
#define PROJECT_SONG 4u
#define PROJECT_SOUNDS 5u
#define PROJECT_RECORDING 6u
#define PROJECT_RATE 7u
#define PROJECT_CIRCLE 8u
#define PROJECT_ANSWERS 9u

// the kinds of a track, and the channel of an instrument that takes each channel of its song
#define TRACK_NONE 0u
#define TRACK_INSTRUMENT 1u
#define TRACK_AUDIO 2u
#define TRACK_REVERB 3u
#define TRACK_CHORUS 4u
#define TRACK_GROUP 5u
#define TRACK_COMPRESSOR 6u
#define TRACK_EACH_CHANNEL 0xffffffffu
#define TRACK_MIDI_CHANNELS 16u

// A track, and the next frame `at` that it plays. An instrument has its song with the bytes and the path of its file,
// the next event, and its module. `piece` has the last block of the module, whose frames from `piece_from` up to
// `piece_count` did not play yet. `other_port` counts the events of a port past the first. `live` is 1 for an
// instrument that takes the messages of a MIDI port. Such an instrument can have a song too.
//
// `rests` is 1 for a track whose song stays at its place. The sounds that began still go on, and new keys sound.
// `cycle` is the part of the song that goes around, and the track turns at its end by itself. An instrument lifts the
// keys of its song there, and the sounds fade on.
// `sounding` has a bit for each key that the song has down in the module, two words for each channel of MIDI
//
// An audio track has its recording, which starts at the frame `start`. An effect has a module, whose voices do not
// play, and `macro` is its setting. A compressor has its settings and its gain
typedef struct
{
    embed_u32 kind;
    embed_u32 channel;
    embed_u64 at;
    MidiSong song;
    void *text;
    char path[MUSIC_PATH_BYTES];
    Synth *synth;
    embed_u32 event;
    embed_u32 other_port;
    embed_u32 live;
    embed_u32 rests;
    MusicCycle cycle;
    embed_u64 sounding[TRACK_MIDI_CHANNELS][2];
    embed_u32 macro;
    embed_i32 piece[SYNTH_BLOCK * SYNTH_SIDES];
    embed_u32 piece_from;
    embed_u32 piece_count;
    ToneSample sample;
    embed_u64 start;
    Compressor compressor;
} MusicTrack;

// A song that waits for the play of a track, with the bytes of its file. `channel` is the channel of the mix, and
// `after` the one that came after it. `taken` is 1 once the track has it, and the cells here are the old ones then
typedef struct TrackSong
{
    MidiSong song;
    void *text;
    embed_u32 channel;
    embed_atomic_u32 taken;
    struct TrackSong *after;
} TrackSong;

// The song in the `length` bytes at `bytes`, with its times in frames. Its events take a persistent cell, which the
// caller gives back. The answer is PROJECT_READ, PROJECT_SONG or PROJECT_NO_CELL, and a refusal leaves no cell
embed_u32 track_song_read(MidiSong *song, const void *bytes, embed_u32 length);
// The song of `next` into `track` in place of its own, which goes into `next`, between two calls of track_played. It
// goes on at the same frame. A key that is down goes up now where the new song does not lift it. The module keeps its
// sounds and its controllers, and thus the two songs should differ in their notes alone
void track_song_put(MusicTrack *track, TrackSong *next);
// the song at `path` into `track`, with its times in frames and with no module. The answer is a PROJECT_*
embed_u32 track_song(MusicTrack *track, const char *path);
// The track of the song at `path` with the sounds of `set`. `channel` is the channel of MIDI that it takes, from 0, or
// TRACK_EACH_CHANNEL. The answer is a PROJECT_*, and the caller ends the track after a refusal too
embed_u32 track_instrument(MusicTrack *track, const char *path, ToneSet *set, embed_u32 channel);
// An instrument with no song and with the sounds of `set`, for the messages of the channel `channel`
embed_u32 track_live(MusicTrack *track, ToneSet *set, embed_u32 channel);
// The message `message` of a MIDI port into the module of `track`, between two calls of track_played. A message that
// names a program has its recordings read ahead
void track_message(MusicTrack *track, const MidiMessage *message);
// the track of the recording at `path` from the frame `start` on
embed_u32 track_audio(MusicTrack *track, const char *path, embed_u64 start);
// the effect `kind`, TRACK_REVERB or TRACK_CHORUS, with the setting `macro` of the manual, from 0 to 7
embed_u32 track_effect(MusicTrack *track, embed_u32 kind, embed_u32 macro);
// The instrument `track` made to take the messages of a MIDI port, where `live` is 1, or its song alone. Then
// the read of the recordings of its programs goes ahead (project_arrived)
void track_keyed(MusicTrack *track, embed_u32 live);
// `track` at the frame `frame` of the song, and silent. Its module gets each message before that frame but the notes.
// Thus it has the sounds and the controllers that the song has there. A note that began before it does not sound
void track_located(MusicTrack *track, embed_u64 frame);
// the work of the track `context`, as a MixWork
int track_played(void *context, embed_i64 *const side[MIX_INPUTS], embed_u32 count, int sounds);
// the frame of the song after the last one of `track`, with no sound that goes on after its last event
embed_u64 track_end(const MusicTrack *track);
// the cells of `track` given back
void track_ended(MusicTrack *track);

#endif

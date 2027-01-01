// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// session.h: a project (project.h) that a person works on. It starts and stops at any place, and it takes keys and
// settings of the mixer while it plays. One thread has the session, and no call waits for the sound (session.c).
//
// A project plays through the ring of play.h. While a person plays keys, the thread of the device makes the sound at
// once. The output is open only while something can sound, and thus a session that stands still costs no time
#ifndef REDDO_SESSION_H
#define REDDO_SESSION_H
#include "key_log.h"
#include "play.h"

// A session. `read` is 1 while it has a project, and `channel` has the settings of its mixer as the last call set them.
// `place` is the frame of the song where the output opened, and `rolls` is 1 while the song goes on. `keyed` is the
// channel that takes the keys, or MIX_MASTER.
//
// `feeder` is the ticket of the job that plays a project with no keys ahead, `feeds` is 1 while that job runs, and
// `stops` ends it. One session of a program sounds at a time. `sounds` is 1 while the output is open. `begun` is the
// clock at its open. `owed` has a bit for each setting of a channel that the play had no room for, and the next look at
// the session gives it.
//
// `log` has each key of the session from the log's begin on (key_log_begun), which the caller does and ends. `records`
// is 1 while the keys go into `take`, a range of the log. `late` is the range of the last keys that came with no
// record, for a person who wants them after all. They are from one open output, whose number is `late_open`. `opens`
// counts the outputs.
//
// `cycle` is the part of the song that goes around, as a person wants it. `turns` is that of the output that is open,
// and `late_turns` and `take_turns` are those of the two ranges. The places of the log go on over the turns. `heard` is
// such a place too, where the last output closed.
//
// `punch_in` and `punch_out` are the frames of the song where the next take begins and ends. A `punch_out` of 0 is
// none. `take_most` is the last frame that the take can have.
//
// `time` has the tempos and the time signatures of the first instrument. `clicks` is 1 while the metronome clicks in
// the song, and `click_owed` is 1 where the play had no room for that. `bars` is the count of the bars before the next
// start, and `lead` is the count of the frames of them in the play that sounds.
//
// `song` is the song of each instrument as the last call gave it, for the thread of the session. The play can have an
// older one for a moment. `given` is the first song that the play did not give back yet
typedef struct
{
    MusicProject project;
    MusicPlay play;
    AudioDevice device;
    MidiDevice midi;
    MixChannel channel[MIX_CHANNELS];
    embed_u32 read;
    embed_u64 place;
    embed_u32 rolls;
    embed_u32 keyed;
    embed_u32 feeder;
    embed_atomic_u32 stops;
    embed_u32 feeds;
    embed_u32 sounds;
    embed_u64 begun;
    embed_u32 owed[MIX_CHANNELS];
    MidiSong song[MIX_CHANNELS];
    TrackSong *given;
    MusicTime time;
    embed_u32 clicks;
    embed_u32 click_owed;
    embed_u32 bars;
    embed_u64 lead;
    embed_u32 records;
    KeyLog log;
    KeyRange take;
    KeyRange late;
    embed_u32 opens;
    embed_u32 late_open;
    MusicCycle cycle;
    MusicCycle turns;
    MusicCycle late_turns;
    MusicCycle take_turns;
    embed_u64 heard;
    embed_u64 punch_in;
    embed_u64 punch_out;
    embed_u64 take_most;
} MusicSession;

// The project at `path` into `session`, in place of the one before, at its start. The answer is a PROJECT_*, with the
// file and the line of a refusal in `project`
embed_u32 session_read(MusicSession *session, const char *path);
// The project `project` of the session, which the caller read, taken on. The answer is that of the read, `answer`
embed_u32 session_taken(MusicSession *session, embed_u32 answer);
// the song on, where `rolls` is 1, or stopped at its place. The answer is a PROJECT_*, or RENDER_NO_OUTPUT
embed_u32 session_rolled(MusicSession *session, embed_u32 rolls);
// the song at the frame `frame`, and it goes on from there where it went on
embed_u32 session_located(MusicSession *session, embed_u64 frame);
// The instrument on `channel` takes keys from now on, those of each MIDI keyboard too. MIX_MASTER is for none
embed_u32 session_keyed(MusicSession *session, embed_u32 channel);
// The `length` bytes at `bytes` as the MIDI file of the instrument on `channel`, and of each one that plays the same
// file. The session copies them, and the file on the disk stays. A song that goes on has them after the frames that are
// ahead in the ring, and its sound goes on (track_song_put). A refusal leaves each song as it was
embed_u32 session_song_given(MusicSession *session, embed_u32 channel, const void *bytes, embed_u32 length);
// the metronome in the song, where `clicks` is 1. A render has no click
void session_clicked(MusicSession *session, embed_u32 clicks);
// The next start of the song comes after `bars` bars of the metronome, where a channel takes the keys. The keys sound
// there too. A take has those that are still down at the start, as notes from there on
void session_counted(MusicSession *session, embed_u32 bars);
// The keys into a take from now on, where `records` is 1. 0 ends that, and the keys that came stay in `take` up to the
// next one. A stop of the song, another place and another channel of the keys end it too. The answer is 0 where the
// song does not go on, no channel takes keys or the log takes no more
int session_recorded(MusicSession *session, embed_u32 records);
// The song goes around in `cycle` from now on while it plays, or through to its end for one of zeros. A cycle below 100
// ms is none, and a song that starts after its end plays on. The answer is a PROJECT_*
embed_u32 session_cycled(MusicSession *session, const MusicCycle *cycle);
// The frames where the next takes begin and end while the song goes on through them. 0 for `from` is a take from its
// start on, and 0 for `to` is one up to its stop. A take that starts after `to` has no end there
void session_punched(MusicSession *session, embed_u64 from, embed_u64 to);
// Whether `late` has keys, which then end now. They are those since the song last started, stopped or moved, or since
// the last record. A pause of 30 seconds in a song that stands still begins anew, and so does the first key after this
// call
int session_remembered(MusicSession *session);
// the setting `what` of the channel `channel`, a PLAY_TURN_* but the key, at `value`
void session_turned(MusicSession *session, embed_u32 what, embed_u32 channel, embed_i32 value);
// A message of a key, with its status and its two data bytes, to the channel of the keys. The answer is 0 where no
// channel takes keys
int session_struck(MusicSession *session, embed_u32 status, embed_u32 first, embed_u32 second);
// the frame after the last one of each track (project_end)
embed_u64 session_end(const MusicSession *session);
// The frame of the song that the output plays now, and the one of its start while the metronome counts
embed_u64 session_place(const MusicSession *session);
// A look at the session, each few milliseconds while it sounds. It stops a song that came to its end, and the answer is
// then PROJECT_READ as it is while all goes well. RENDER_NO_OUTPUT is for an output that gives no sign
embed_u32 session_watched(MusicSession *session);
void session_ended(MusicSession *session);

#endif

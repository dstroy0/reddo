// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_edit.c: the edit of a Standard MIDI File (midi_edit.h). An edit changes one track. Two walks go over it: the
// first finds the track and the events that go, and the second copies.
//
// The copy takes the bytes between two changes as one run. An event after a change gets a new delta time, and its
// status where it had the running one. The count of the track is right at the end, and the other chunks stay
#include "midi_edit.h"

#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"

#define NOTE_OFF 0x80u
#define NOTE_ON 0x90u
// the bytes of the count of a chunk, which are before its first byte
#define CHUNK_COUNT 4u
// the most bytes of a delta time and of a message of a channel
#define DELTA_MOST 4u
#define MESSAGE_BYTES 3u
// the largest delta time, which has 28 bits
#define DELTA_LAST 0x0fffffffULL
// the bytes of the event for the end of a track, with its delta time of 0
#define END_BYTES 4u
#define END_EVENT 0x00ff2f00u
// the status, the type and the count of the data of a tempo, and the bytes of its data
#define TEMPO_HEAD 0x00ff5103u
#define TEMPO_BYTES 3u
// the same of a time signature
#define METER_HEAD 0x00ff5804u
#define METER_BYTES 4u
#define MARK_HEAD_BYTES 3u
// the clocks of MIDI in a whole note, and the notes of 1/32 in a quarter note
#define WHOLE_CLOCKS 96u
#define QUARTER_PARTS 8u
// the events of a note, which are the most that one edit takes
#define CHANGES 2u
// the kinds of a message with one data byte, a program and the pressure of a channel
#define ONE_DATA_FIRST 0xc0u
#define ONE_DATA_LAST 0xdfu

// An edit: the song, the chunk of its track, the messages to put, and the places of the events to take. `mark` is a
// tempo or a time signature to put, or EMBED_NULL, and `place` is that of the event after it. Then the file
// that it makes: its bytes, its room, and the bytes there. `copied` is the place of the song up to which it has them,
// and `last` the tick of its last event. `loose` is 1 where the next event needs a new delta time
typedef struct
{
    const MidiSong *song;
    embed_u32 body;
    embed_u32 end;
    const MidiPut *put;
    embed_u32 puts;
    embed_u32 cut[CHANGES];
    embed_u32 cuts;
    const MidiEvent *mark;
    embed_u32 place;
    embed_u8 *out;
    embed_u32 room;
    embed_u32 size;
    embed_u32 copied;
    embed_u64 last;
    embed_u32 loose;
    unsigned int answer;
} MidiEdit;

// room for `bytes` more bytes, or the edit refuses
static int roomy(MidiEdit *edit, embed_u32 bytes)
{
    if ((edit->answer == MIDI_READ) && (bytes > (edit->room - edit->size)))
    {
        edit->answer = MIDI_NO_ROOM;
    }
    return edit->answer == MIDI_READ;
}

// the bytes of the song up to `to` copied
static void copied_to(MidiEdit *edit, embed_u32 to)
{
    const embed_u32 bytes = to - edit->copied;
    if ((bytes != 0u) && roomy(edit, bytes))
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = edit->out + edit->size, .src = edit->song->bytes + edit->copied,
                   .bytes = bytes);
        edit->size += bytes;
    }
    edit->copied = to;
}

// the low `bytes` bytes of `value`, 4 at most, with the highest one first
static void word_put(MidiEdit *edit, embed_u32 value, embed_u32 bytes)
{
    embed_u8 word[4];
    if (roomy(edit, bytes))
    {
        (void)EMBED_CALL(magna_extremitas.wr, EndianCfg, .dst = word, .val = (embed_u64)value << (32u - (8u * bytes)),
                         .width = MMGR_ENDIAN_32);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = edit->out + edit->size, .src = word, .bytes = bytes);
        edit->size += bytes;
    }
}

// The delta time up to `tick`, which has 7 bits in each byte. The top bit is 1 in each byte but the last
static void delta_put(MidiEdit *edit, embed_u64 tick)
{
    const embed_u64 delta = tick - edit->last;
    if (delta > DELTA_LAST)
    {
        edit->answer = MIDI_TOO_LONG;
        return;
    }
    // the value has 28 bits
    const embed_u32 value = (embed_u32)delta;
    const embed_u32 wide =
        (value & 0x7fu) | ((value & 0x3f80u) << 1u) | ((value & 0x1fc000u) << 2u) | ((value & 0xfe00000u) << 3u);
    const embed_u32 bytes =
        1u + ((value > 0x7fu) ? 1u : 0u) + ((value > 0x3fffu) ? 1u : 0u) + ((value > 0x1fffffu) ? 1u : 0u);
    word_put(edit, wide | (0x80808000u & ((bytes < DELTA_MOST) ? ((1u << (8u * bytes)) - 1u) : 0xffffffffu)), bytes);
    edit->last = tick;
}

// the messages that come before an event at `tick`, or each one left for the end of the track
static void messages_put(MidiEdit *edit, embed_u32 *next, const MidiTrack *track, int ended)
{
    while ((*next < edit->puts) && (ended || (edit->put[*next].tick < track->time) ||
                                    ((edit->put[*next].tick == track->time) && (edit->put[*next].late == 0u))))
    {
        const MidiPut *const message = &edit->put[*next];
        const int one = (message->status >= ONE_DATA_FIRST) && (message->status <= ONE_DATA_LAST);
        const embed_u32 head = ((embed_u32)message->status << 8u) | message->first;
        copied_to(edit, track->from);
        delta_put(edit, message->tick);
        word_put(edit, one ? head : ((head << 8u) | message->second), one ? (MESSAGE_BYTES - 1u) : MESSAGE_BYTES);
        edit->loose = 1u;
        *next += 1u;
    }
}

// the tempo or the time signature of `edit` put ahead of the event at its place
static void mark_put(MidiEdit *edit, const MidiTrack *track)
{
    const MidiEvent *const mark = edit->mark;
    if ((mark == EMBED_NULL) || (track->from != edit->place))
    {
        return;
    }
    const int tempo = mark->status == MIDI_TEMPO;
    copied_to(edit, track->from);
    delta_put(edit, mark->time);
    word_put(edit, tempo ? TEMPO_HEAD : METER_HEAD, MARK_HEAD_BYTES);
    word_put(edit,
             tempo ? mark->at
                   : (((embed_u32)mark->first << 24u) | ((embed_u32)mark->second << 16u) |
                      ((WHOLE_CLOCKS >> mark->second) << 8u) | QUARTER_PARTS),
             tempo ? TEMPO_BYTES : METER_BYTES);
    edit->loose = 1u;
}

// the track of `edit` copied with its changes
static void track_edited(MidiEdit *edit)
{
    MidiSong walked = *edit->song;
    walked.events = EMBED_NULL;
    MidiTrack track = {.end = edit->end, .at = edit->body};
    embed_u32 next = 0u;
    int ended = 0;
    while ((edit->answer == MIDI_READ) && !ended && (track.at < track.end))
    {
        edit->answer = midi_stepped(&walked, &track, &ended);
        messages_put(edit, &next, &track, ended);
        mark_put(edit, &track);
        if (((edit->cuts > 0u) && (edit->cut[0] == track.from)) || ((edit->cuts > 1u) && (edit->cut[1] == track.from)))
        {
            copied_to(edit, track.from);
            edit->copied = track.at;
            edit->loose = 1u;
            continue;
        }
        // a note can go on past the end of the track, which then ends with it
        const embed_u64 tick = (track.time > edit->last) ? track.time : edit->last;
        if (edit->loose != 0u)
        {
            copied_to(edit, track.from);
            delta_put(edit, tick);
            word_put(edit, track.status, (track.stated != 0u) ? 0u : 1u);
            edit->copied = track.body;
            edit->loose = 0u;
        }
        edit->last = tick;
    }
    copied_to(edit, track.at);
    if (!ended && (edit->answer == MIDI_READ))
    {
        // a track with no event for its end gets one after a note past its last event
        track.from = track.at;
        messages_put(edit, &next, &track, 1);
        mark_put(edit, &track);
        word_put(edit, END_EVENT, END_BYTES);
    }
}

// the song of `edit` with its changes, whose bytes go into `size_out`
static unsigned int song_edited(MidiEdit *edit, embed_u32 *size_out)
{
    copied_to(edit, edit->body);
    const embed_u32 from = edit->size;
    track_edited(edit);
    copied_to(edit, edit->end);
    const embed_u32 bytes = edit->size - from;
    copied_to(edit, edit->song->length);
    if (edit->answer == MIDI_READ)
    {
        (void)EMBED_CALL(magna_extremitas.wr, EndianCfg, .dst = edit->out + (from - CHUNK_COUNT), .val = bytes,
                         .width = MMGR_ENDIAN_32);
        *size_out = edit->size;
    }
    return edit->answer;
}

// The chunk of the next track of `song` from `*at` on into `edit`, 0 where no track follows
static int chunk_found(const MidiSong *song, MidiEdit *edit, embed_u32 *at)
{
    embed_u32 body = 0u;
    embed_u32 end = 0u;
    if (!midi_chunk(song, at, &body, &end))
    {
        return 0;
    }
    edit->body = body;
    edit->end = end;
    return 1;
}

unsigned int midi_note_put(const MidiSong *song, const MidiNote *note, embed_u8 *out, embed_u32 room,
                           embed_u32 *size_out)
{
    // the numbers of a message are below 128, and a channel below 16
    const MidiPut put[CHANGES] = {{.tick = note->tick,
                                   .late = 1u,
                                   .status = (embed_u8)(NOTE_ON | note->channel),
                                   .first = (embed_u8)note->key,
                                   .second = (embed_u8)note->velocity},
                                  {.tick = note->tick + note->ticks,
                                   .status = (embed_u8)(NOTE_OFF | note->channel),
                                   .first = (embed_u8)note->key}};
    return midi_messages_put(song, put, CHANGES, out, room, size_out);
}

unsigned int midi_messages_put(const MidiSong *song, const MidiPut *put, embed_u32 puts, embed_u8 *out, embed_u32 room,
                               embed_u32 *size_out)
{
    if ((song->format > 1u) || (song->tracks == 0u))
    {
        return MIDI_FORMAT;
    }
    const embed_u32 channel = (puts != 0u) ? (put[0].status & 0x0fu) : 0u;
    MidiEdit edit = {.song = song, .out = out, .room = room, .put = put, .puts = puts};
    embed_u32 at = 0u;
    int found = 0;
    while (!found && chunk_found(song, &edit, &at))
    {
        MidiSong walked = *song;
        walked.events = EMBED_NULL;
        MidiTrack track = {.end = edit.end, .at = edit.body};
        int ended = 0;
        while (!found && !ended && (track.at < track.end) && (midi_stepped(&walked, &track, &ended) == MIDI_READ))
        {
            found = (track.status < MIDI_EXCLUSIVE) && ((track.status & 0x0fu) == channel) && (track.port == 0u);
        }
    }
    return (edit.body != 0u) ? song_edited(&edit, size_out) : MIDI_DAMAGED;
}

unsigned int midi_note_cut(const MidiSong *song, embed_u32 channel, embed_u32 key, embed_u64 tick, embed_u8 *out,
                           embed_u32 room, embed_u32 *size_out)
{
    if (song->format > 1u)
    {
        return MIDI_FORMAT;
    }
    MidiEdit edit = {.song = song, .out = out, .room = room};
    embed_u32 at = 0u;
    while ((edit.cuts == 0u) && chunk_found(song, &edit, &at))
    {
        MidiSong walked = *song;
        walked.events = EMBED_NULL;
        MidiTrack track = {.end = edit.end, .at = edit.body};
        int ended = 0;
        while ((edit.cuts < CHANGES) && !ended && (track.at < track.end) &&
               (midi_stepped(&walked, &track, &ended) == MIDI_READ))
        {
            const embed_u32 kind = track.status & 0xf0u;
            const int own = ((kind == NOTE_ON) || (kind == NOTE_OFF)) && ((track.status & 0x0fu) == channel) &&
                            (track.first == key) && (track.port == 0u);
            // a note on with a velocity of 0 is a release
            const int begins = (kind == NOTE_ON) && (track.second != 0u);
            if (own && ((edit.cuts == 0u) ? (begins && (track.time == tick)) : !begins))
            {
                edit.cut[edit.cuts] = track.from;
                edit.cuts += 1u;
            }
        }
    }
    return (edit.cuts != 0u) ? song_edited(&edit, size_out) : MIDI_NO_NOTE;
}

embed_u64 midi_tick(const MidiSong *song, embed_u64 quarters)
{
    const embed_u64 parts = quarters * song->division;
    const embed_u64 up = (parts + MIDI_QUARTER - 1ULL) / MIDI_QUARTER;
    // the quarter notes of a tick have no fraction, and thus the tick that gave them can be the one after
    return ((up * MIDI_QUARTER / song->division) == quarters) ? up : (parts / MIDI_QUARTER);
}

unsigned int midi_mark_put(const MidiSong *song, const MidiEvent *mark, embed_u8 *out, embed_u32 room,
                           embed_u32 *size_out)
{
    if ((song->format > 1u) || ((song->division & 0x8000u) != 0u))
    {
        return MIDI_FORMAT;
    }
    MidiEdit edit = {.song = song, .out = out, .room = room, .mark = mark};
    MidiEdit walk = edit;
    embed_u32 at = 0u;
    while (chunk_found(song, &walk, &at))
    {
        MidiEvent event;
        MidiSong walked = *song;
        walked.events = &event;
        MidiTrack track = {.end = walk.end, .at = walk.body};
        const int first = edit.body == 0u;
        int placed = !first;
        int ended = 0;
        edit.body = first ? walk.body : edit.body;
        edit.end = first ? walk.end : edit.end;
        while (!ended && (track.at < track.end))
        {
            // the table has one place, for the event of this step
            walked.count = 0u;
            const unsigned int answer = midi_stepped(&walked, &track, &ended);
            if (answer != MIDI_READ)
            {
                return answer;
            }
            // the name of a track and the other texts of a tick stay ahead of it
            if (!placed &&
                (ended || (track.time > mark->time) || ((track.time == mark->time) && (track.status != MIDI_TEMPO))))
            {
                edit.place = track.from;
                placed = 1;
            }
            // of two at one tick, the last one of the file counts
            if ((walked.count != 0u) && (event.status == mark->status) && (event.time == mark->time))
            {
                edit.body = walk.body;
                edit.end = walk.end;
                edit.place = track.from;
                edit.cut[0] = track.from;
                edit.cuts = 1u;
                placed = 1;
            }
        }
        edit.place = placed ? edit.place : track.at;
    }
    return (edit.body != 0u) ? song_edited(&edit, size_out) : MIDI_DAMAGED;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi.c: the read of a Standard MIDI File (midi.h). A file is chunks, each with a type of 4 bytes, a count of 4 bytes
// and its bytes. The walk takes the head and the tracks, and it jumps over each chunk of another type.
//
// An event is its delta time, its status and its data, 7 bytes at most before the data of a long event. One load of 8
// bytes thus has the whole event, and shifts take it apart
#include "midi.h"

#include "base/sort/sort.h"
#include "clz/clz.h"
#include "endian/endian.h"
#include "music_rules.h"

// the bytes of the head of a chunk, and the least bytes of the chunk of the head of the file
#define MIDI_CHUNK 8u
#define MIDI_HEAD 6u
// the most bytes of a number with 7 bits in each byte
#define MIDI_NUMBER_BYTES 4u
// the types of the meta events that the read takes, with the count of the data of each
#define META_PORT 0x21u
#define META_PORT_BYTES 1u
#define META_END 0x2fu
#define META_TEMPO 0x51u
#define META_TEMPO_BYTES 3u
#define META_METER 0x58u
#define META_METER_BYTES 4u
#define MICROSECONDS 1000000u

// A number of the file with 7 bits in each byte, and the bytes that it takes, 0 for a number that has no end
typedef struct
{
    embed_u32 value;
    embed_u32 bytes;
} MidiNumber;

// The 8 bytes at `at` of the song with the first byte highest. Each byte past the end of the file is 0. A load near the
// end takes the last 8 bytes, and a file that comes here has more than that
static embed_u64 bytes_at(const MidiSong *song, embed_u32 at)
{
    if (at >= song->length)
    {
        return 0ULL;
    }
    const embed_u32 left = song->length - at;
    const embed_u32 past = (left < 8u) ? (8u - left) : 0u;
    return EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = song->bytes + (at - past), .width = MMGR_ENDIAN_64)
           << (8u * past);
}

// The number at the top of `word`. The top bit of a byte is 1 where another byte follows. The first byte with a 0 there
// ends the number, and the shifts close the gaps of those bits
static MidiNumber number_of(embed_u64 word)
{
    const embed_u64 ends = ~word & 0x8080808000000000ULL;
    if (ends == 0ULL)
    {
        return (MidiNumber){0u, 0u};
    }
    // the count of zeros is below 32 here, and thus the bytes are 1 to 4
    const embed_u32 bytes = ((embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = ends) / 8u) + 1u;
    const embed_u64 all = word >> (64u - (8u * bytes));
    const embed_u64 value =
        (all & 0x7fULL) | ((all >> 1u) & 0x3f80ULL) | ((all >> 2u) & 0x1fc000ULL) | ((all >> 3u) & 0xfe00000ULL);
    // the value has 28 bits
    return (MidiNumber){(embed_u32)value, bytes};
}

// the event `event` at the end of the list of `song`, which has no table in the pass of the count
static void event_put(MidiSong *song, MidiEvent event)
{
    event.order = song->count;
    if (song->events != EMBED_NULL)
    {
        song->events[song->count] = event;
    }
    song->count += 1u;
}

// The long event of `track` with the status `status`, whose bytes after the status are at `track->at`. It is an
// exclusive message or a meta event. `ended` gets 1 at the end of the track
static unsigned int long_event_read(MidiSong *song, MidiTrack *track, embed_u32 status, int *ended)
{
    embed_u64 word = bytes_at(song, track->at);
    const int meta = status == MIDI_TEMPO;
    const embed_u32 type = meta ? (embed_u32)(word >> 56u) : 0u;
    const embed_u32 typed = meta ? 1u : 0u;
    const MidiNumber length = number_of(word << (8u * typed));
    const embed_u64 data = (embed_u64)track->at + typed + length.bytes;
    if ((length.bytes == 0u) || ((data + length.value) > track->end))
    {
        return MIDI_DAMAGED;
    }
    // the data is inside the track, and a place in the file has 32 bits
    const embed_u32 at = (embed_u32)data;
    track->at = at + length.value;
    // an exclusive message and a meta event both end the running status
    track->running = 0u;
    word = bytes_at(song, at);
    if (!meta)
    {
        event_put(song, (MidiEvent){.time = track->time,
                                    .status = (embed_u8)status,
                                    .port = (embed_u8)track->port,
                                    .at = at,
                                    .length = length.value});
    }
    else if ((type == META_TEMPO) && (length.value >= META_TEMPO_BYTES))
    {
        event_put(song, (MidiEvent){.time = track->time, .status = MIDI_TEMPO, .at = (embed_u32)(word >> 40u)});
    }
    else if ((type == META_METER) && (length.value >= META_METER_BYTES))
    {
        event_put(song, (MidiEvent){.time = track->time,
                                    .status = MIDI_METER,
                                    .first = (embed_u8)(word >> 56u),
                                    .second = (embed_u8)((word >> 48u) & 0xffu)});
    }
    else if ((type == META_PORT) && (length.value >= META_PORT_BYTES))
    {
        track->port = (embed_u32)(word >> 56u);
    }
    *ended = meta && (type == META_END);
    return MIDI_READ;
}

unsigned int midi_stepped(MidiSong *song, MidiTrack *track, int *ended)
{
    embed_u64 word = bytes_at(song, track->at);
    track->from = track->at;
    const MidiNumber delta = number_of(word);
    if (delta.bytes == 0u)
    {
        return MIDI_DAMAGED;
    }
    word <<= 8u * delta.bytes;
    track->body = track->at + delta.bytes;
    track->time += delta.value;
    if (track->time > MIDI_TICKS_MOST)
    {
        return MIDI_TOO_LONG;
    }
    embed_u32 status = (embed_u32)(word >> 56u);
    const int stated = status >= 0x80u;
    track->at += delta.bytes + (stated ? 1u : 0u);
    status = stated ? status : track->running;
    word <<= stated ? 8u : 0u;
    track->status = status;
    track->stated = stated ? 1u : 0u;
    if ((status == MIDI_EXCLUSIVE) || (status == MIDI_ESCAPE) || (status == MIDI_TEMPO))
    {
        return long_event_read(song, track, status, ended);
    }
    // a program change and a pressure of a channel have one data byte, and each other message has two
    const embed_u32 kind = status >> 4u;
    const embed_u32 data = ((kind == 0xcu) || (kind == 0xdu)) ? 1u : 2u;
    const embed_u64 high = (data == 1u) ? 0x8000000000000000ULL : 0x8080000000000000ULL;
    // a status of 0 is a data byte with no running status, and one from f1 on is no event of a file
    if ((status < 0x80u) || (status > MIDI_EXCLUSIVE) || ((word & high) != 0ULL) || ((track->at + data) > track->end))
    {
        return MIDI_DAMAGED;
    }
    track->at += data;
    track->running = status;
    track->first = (embed_u32)(word >> 56u);
    track->second = (data == 2u) ? (embed_u32)((word >> 48u) & 0xffu) : 0u;
    // the data bytes are below 128
    event_put(song, (MidiEvent){.time = track->time,
                                .status = (embed_u8)status,
                                .first = (embed_u8)track->first,
                                .second = (embed_u8)track->second,
                                .port = (embed_u8)track->port});
    return MIDI_READ;
}

// The events of the track from `at` to `end` of the file. The tracks of format 2 follow each other, and thus such a
// track begins at the end of the one before
static unsigned int track_read(MidiSong *song, embed_u32 at, embed_u32 end)
{
    MidiTrack track = {.end = end, .at = at, .time = (song->format == 2u) ? song->end : 0ULL};
    unsigned int answer = MIDI_READ;
    int ended = 0;
    // a track with no event for its end stops at the end of its chunk
    while ((answer == MIDI_READ) && !ended && (track.at < end))
    {
        answer = midi_stepped(song, &track, &ended);
    }
    song->end = (track.time > song->end) ? track.time : song->end;
    return answer;
}

// the head of the file into `song`. `next` gets the place of the chunk after it
static unsigned int head_read(MidiSong *song, embed_u64 *next)
{
    if (song->length < (MIDI_CHUNK + MIDI_HEAD))
    {
        return MIDI_NOT_MIDI;
    }
    const embed_u64 chunk = bytes_at(song, 0u);
    const embed_u32 mark = music_mark(MUSIC_WORDS_MIDI, MUSIC_MIDI_HEAD);
    // the high 32 bits are the type of the chunk, and the low 32 bits are its count
    const embed_u32 bytes = (embed_u32)chunk;
    if ((mark == 0u) || ((embed_u32)(chunk >> 32u) != mark))
    {
        return MIDI_NOT_MIDI;
    }
    const embed_u64 head = bytes_at(song, MIDI_CHUNK);
    song->format = (embed_u32)(head >> 48u);
    song->tracks = (embed_u32)(head >> 32u) & 0xffffu;
    song->division = (embed_u32)(head >> 16u) & 0xffffu;
    *next = (embed_u64)MIDI_CHUNK + bytes;
    // the low byte of a division of SMPTE is the ticks of a frame, and a time needs one at the least
    const embed_u32 ticks = ((song->division & 0x8000u) != 0u) ? (song->division & 0xffu) : song->division;
    if ((bytes < MIDI_HEAD) || (*next > song->length) || (ticks == 0u))
    {
        return MIDI_DAMAGED;
    }
    return (song->format > 2u) ? MIDI_FORMAT : MIDI_READ;
}

// the chunks of `song` walked, its head and then as many tracks as the head has
static unsigned int song_walked(MidiSong *song)
{
    embed_u64 at = 0ULL;
    song->count = 0u;
    song->end = 0ULL;
    unsigned int answer = head_read(song, &at);
    const embed_u32 mark = music_mark(MUSIC_WORDS_MIDI, MUSIC_MIDI_TRACK);
    embed_u32 tracks = 0u;
    while ((answer == MIDI_READ) && (tracks < song->tracks))
    {
        // the place is inside the file, whose length has 32 bits
        const embed_u64 chunk = ((at + MIDI_CHUNK) <= song->length) ? bytes_at(song, (embed_u32)at) : 0ULL;
        const embed_u64 body = at + MIDI_CHUNK;
        at = body + (chunk & 0xffffffffULL);
        if ((chunk == 0ULL) || (at > song->length))
        {
            answer = MIDI_DAMAGED;
        }
        else if ((embed_u32)(chunk >> 32u) == mark)
        {
            answer = track_read(song, (embed_u32)body, (embed_u32)at);
            tracks += 1u;
        }
    }
    return answer;
}

// the order of two events: by their time, and at one time by their place in the file
static int event_order(const void *one, const void *other)
{
    const MidiEvent *const a = (const MidiEvent *)one;
    const MidiEvent *const b = (const MidiEvent *)other;
    if (a->time != b->time)
    {
        return (a->time < b->time) ? -1 : 1;
    }
    return (a->order < b->order) ? -1 : (int)(a->order > b->order);
}

int midi_chunk(const MidiSong *song, embed_u32 *at, embed_u32 *body_out, embed_u32 *end_out)
{
    const embed_u32 mark = music_mark(MUSIC_WORDS_MIDI, MUSIC_MIDI_TRACK);
    int found = 0;
    while (!found && (((embed_u64)*at + MIDI_CHUNK) <= song->length))
    {
        const embed_u64 chunk = bytes_at(song, *at);
        const embed_u64 end = (embed_u64)*at + MIDI_CHUNK + (chunk & 0xffffffffULL);
        if (end > song->length)
        {
            return 0;
        }
        found = (mark != 0u) && ((embed_u32)(chunk >> 32u) == mark);
        *body_out = *at + MIDI_CHUNK;
        // the end is inside the file, whose length has 32 bits
        *end_out = (embed_u32)end;
        *at = *end_out;
    }
    return found;
}

unsigned int midi_counted(MidiSong *song)
{
    song->events = EMBED_NULL;
    return song_walked(song);
}

unsigned int midi_read(MidiSong *song)
{
    const unsigned int answer = song_walked(song);
    if ((answer == MIDI_READ) && (song->count > 1u))
    {
        sort_records(&(SortRecordsCfg){
            .base = song->events, .count = song->count, .size = EMBED_SIZEOF(MidiEvent), .order = event_order});
    }
    return answer;
}

// The frames of `units` at `rate`, where a second has `second` units. The whole seconds go first, and thus no product
// passes 64 bits
static embed_u64 frames_of(embed_u64 units, embed_u64 second, embed_u32 rate)
{
    return ((units / second) * rate) + (((units % second) * rate) / second);
}

// The quarter notes up to `tick` in 1/MIDI_QUARTER. They come from the ticks, as a count of them from the frames loses
// a part of one at each tempo
static embed_u32 quarters_of(const MidiSong *song, embed_u64 tick)
{
    // a tick has 36 bits
    const embed_u64 quarters = tick * MIDI_QUARTER / song->division;
    return (quarters < 0xffffffffULL) ? (embed_u32)quarters : 0xffffffffu;
}

void midi_timed(MidiSong *song, embed_u32 rate)
{
    const int smpte = (song->division & 0x8000u) != 0u;
    // the high byte is the frames of a second below zero, in two's complement
    const embed_u32 shown = 256u - (song->division >> 8u);
    // the 29 of the file is the drop frame of video, 30000 frames in 1001 seconds
    const int drop = smpte && (shown == 29u);
    const embed_u64 second = !smpte ? ((embed_u64)song->division * MICROSECONDS)
                                    : ((embed_u64)(drop ? 30000u : shown) * (song->division & 0xffu));
    embed_u64 tick_units = !smpte ? MIDI_TEMPO_FIRST : (drop ? 1001u : 1u);
    embed_u64 units = 0ULL;
    embed_u64 last = 0ULL;
    for (embed_u32 at = 0u; at < song->count; at += 1u)
    {
        MidiEvent *const event = &song->events[at];
        units += (event->time - last) * tick_units;
        last = event->time;
        event->time = frames_of(units, second, rate);
        // a division of SMPTE is a time of its own, and no tempo changes it
        if (((event->status == MIDI_TEMPO) || (event->status == MIDI_METER)) && !smpte)
        {
            event->length = quarters_of(song, last);
            tick_units = (event->status == MIDI_TEMPO) ? event->at : tick_units;
        }
    }
    units += (song->end - last) * tick_units;
    song->end = frames_of(units, second, rate);
}

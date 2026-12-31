// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_test.c: the check of the read of a MIDI file. Two tracks at once give one list in the order of time, and the
// events of one time stay in the order of the file. The running status, the numbers of 1 to 4 bytes, the exclusive
// messages, the port and the tempo read as the specification has them. A tempo change gives the exact frame of each
// event after it, for each rate and for each form of the division.
//
// A file cut at any byte refuses, and so does each kind of damage. A change of random
// bytes gives the same answer from the count and from the read. No event is past the end of such a file
#include "../../../../../../includes/reddo/music/midi.h"
#include "../../../check/check.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

#define FILE_BYTES 512u
#define EVENTS_MOST 256u
#define CHANGED_FILES 20000u
// MIDI_TICKS_MOST quarter notes of 16.777215 seconds, at 192000 frames in a second
#define LONGEST_FRAMES 221360915690375086ULL

static MidiEvent s_events[EVENTS_MOST];

// a file under construction, and the place of the count of its open track
typedef struct
{
    embed_u8 bytes[FILE_BYTES];
    embed_u32 at;
    embed_u32 track;
} MidiText;

// the `count` bytes at `bytes` at the end of `text`
static void bytes_put(MidiText *text, const void *bytes, embed_u32 count)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &text->bytes[text->at], .src = bytes, .bytes = count);
    text->at += count;
}

// a text of bytes at the end of `text`, with no end of a text
#define PUT(text_, bytes_) bytes_put((text_), (bytes_), (embed_u32)(EMBED_SIZEOF(bytes_) - 1u))

// the number `value` of 4 bytes, high byte first, at `at` of `text`
static void number_set(MidiText *text, embed_u32 at, embed_u32 value)
{
    const embed_u8 bytes[4] = {(embed_u8)(value >> 24u), (embed_u8)(value >> 16u), (embed_u8)(value >> 8u),
                               (embed_u8)value};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &text->bytes[at], .src = bytes, .bytes = 4u);
}

// the head of a file with `format`, `tracks` and `division`
static void file_begun(MidiText *text, embed_u32 format, embed_u32 tracks, embed_u32 division)
{
    text->at = 0u;
    PUT(text, "MThd\0\0\0\6\0\0\0\0\0\0");
    number_set(text, 8u, (format << 16u) | tracks);
    text->bytes[12] = (embed_u8)(division >> 8u);
    text->bytes[13] = (embed_u8)division;
}

static void track_begun(MidiText *text)
{
    PUT(text, "MTrk\0\0\0\0");
    text->track = text->at;
}

static void track_ended(MidiText *text)
{
    number_set(text, text->track - 4u, text->at - text->track);
}

// the song of `text`, counted and then read into the table. The answer is that of the count where the count refuses
static unsigned int song_read(MidiSong *song, const MidiText *text)
{
    *song = (MidiSong){.bytes = text->bytes, .length = text->at};
    const unsigned int counted = midi_counted(song);
    if ((counted != MIDI_READ) || (song->count > EVENTS_MOST))
    {
        return counted;
    }
    const embed_u32 count = song->count;
    song->events = s_events;
    const unsigned int read = midi_read(song);
    return (song->count == count) ? read : MIDI_DAMAGED;
}

// whether the event `at` of `song` has these values
static int event_is(const MidiSong *song, embed_u32 at, embed_u64 time, embed_u32 status, embed_u32 first,
                    embed_u32 second)
{
    const MidiEvent *const event = &song->events[at];
    return (at < song->count) && (event->time == time) && (event->status == status) && (event->first == first) &&
           (event->second == second);
}

// two tracks of format 1 at 96 ticks for a quarter note: the tempo, and the notes with a running status
static void song_made(MidiText *text)
{
    file_begun(text, 1u, 2u, 96u);
    track_begun(text);
    PUT(text, "\0\xff\x03\4song");
    PUT(text, "\0\xff\x51\3\x07\xa1\x20");
    PUT(text, "\x60\xff\x51\3\x03\xd0\x90");
    PUT(text, "\0\xff\x2f\0");
    track_ended(text);
    track_begun(text);
    PUT(text, "\0\xff\x21\1\1");
    PUT(text, "\0\xc2\x13");
    PUT(text, "\0\x92\x3c\x64");
    PUT(text, "\x60\x3c\0");
    PUT(text, "\0\x40\x50");
    PUT(text, "\0\xf0\5\x7e\x7f\x09\1\xf7");
    PUT(text, "\x81\x40\x82\x40\x11");
    PUT(text, "\0\xff\x2f\0");
    track_ended(text);
}

static void read_checked(void)
{
    MidiText text;
    MidiSong song;
    song_made(&text);
    check_that(song_read(&song, &text) == MIDI_READ, "a file of format 1 with two tracks reads");
    check_that((song.format == 1u) && (song.tracks == 2u) && (song.division == 96u) && (song.count == 8u),
               "the head gives the format, the tracks and the division, and the count has the events that stay");
    check_that(event_is(&song, 0u, 0u, MIDI_TEMPO, 0u, 0u) && (song.events[0].at == 500000u) &&
                   event_is(&song, 1u, 0u, 0xc2u, 0x13u, 0u) && event_is(&song, 2u, 0u, 0x92u, 0x3cu, 0x64u),
               "the events of one time stay in the order of the file");
    check_that(event_is(&song, 3u, 96u, MIDI_TEMPO, 0u, 0u) && (song.events[3].at == 250000u) &&
                   event_is(&song, 4u, 96u, 0x92u, 0x3cu, 0u) && event_is(&song, 5u, 96u, 0x92u, 0x40u, 0x50u),
               "the tracks join by time, and a running status gives the status of the message before");
    const MidiEvent *const exclusive = &song.events[6];
    check_that((exclusive->status == MIDI_EXCLUSIVE) && (exclusive->length == 5u) &&
                   (text.bytes[exclusive->at] == 0x7eu) && (text.bytes[exclusive->at + 4u] == MIDI_ESCAPE),
               "an exclusive message has the place and the count of its bytes");
    check_that(event_is(&song, 7u, 288u, 0x82u, 0x40u, 0x11u) && (song.end == 288u),
               "a delta time of two bytes reads, and the end is that of the last track");
    check_that((song.events[0].port == 0u) && (song.events[2].port == 1u) && (song.events[7].port == 1u),
               "a port goes to the events of its own track");
}

static void times_checked(void)
{
    MidiText text;
    MidiSong song;
    song_made(&text);
    (void)song_read(&song, &text);
    midi_timed(&song, 48000u);
    // 96 ticks at half a second for a quarter note, then 192 ticks at a quarter of a second for one
    check_that((song.events[2].time == 0u) && (song.events[4].time == 24000u) && (song.events[7].time == 48000u) &&
                   (song.end == 48000u),
               "a tempo gives the frames of the events after it");

    // a song of no even step: each time is the floor of the exact one, and no error adds up
    file_begun(&text, 0u, 1u, 7u);
    track_begun(&text);
    PUT(&text, "\0\xff\x51\3\x06\x8a\x1b");
    for (embed_u32 at = 0u; at < 100u; at += 1u)
    {
        PUT(&text, "\1\xc0\1");
    }
    track_ended(&text);
    int exact = song_read(&song, &text) == MIDI_READ;
    midi_timed(&song, 44100u);
    for (embed_u32 at = 1u; at <= 100u; at += 1u)
    {
        exact = exact && (song.events[at].time == (((embed_u64)at * 428571u * 44100u) / 7000000u));
    }
    check_that(exact, "a hundred steps of an odd tempo have no drift");
    check_that(song.end == song.events[100].time, "a track with no event for its end stops at the end of its chunk");

    static const struct
    {
        embed_u32 division;
        embed_u64 frame;
    } video[4] = {{0xe728u, 48000u}, {0xe828u, 50000u}, {0xe328u, 40040u}, {0xe250u, 20000u}};
    int right = 1;
    for (embed_u32 at = 0u; at < 4u; at += 1u)
    {
        // 1000 ticks, with a tempo before them that changes nothing
        file_begun(&text, 0u, 1u, video[at].division);
        track_begun(&text);
        PUT(&text, "\0\xff\x51\3\0\0\1\x87\x68\xc0\1\0\xff\x2f\0");
        track_ended(&text);
        right = right && (song_read(&song, &text) == MIDI_READ);
        midi_timed(&song, 48000u);
        right = right && (song.events[1].time == video[at].frame);
    }
    check_that(right, "a division of 25, 24, 29 and 30 frames gives its own time, and no tempo changes it");

    // the last tick that a song can have, at the slowest tempo
    song = (MidiSong){.division = 1u, .events = s_events, .count = 1u, .end = MIDI_TICKS_MOST};
    s_events[0] = (MidiEvent){.time = 0u, .status = MIDI_TEMPO, .at = 0xffffffu};
    midi_timed(&song, 192000u);
    check_that(song.end == LONGEST_FRAMES, "the longest song stays in 64 bits");
}

static void forms_checked(void)
{
    MidiText text;
    MidiSong song;
    // the numbers of the table of the specification, as delta times
    static const struct
    {
        const char *bytes;
        embed_u32 count;
        embed_u32 value;
    } numbers[8] = {{"\x40", 1u, 0x40u},
                    {"\x7f", 1u, 0x7fu},
                    {"\x81\0", 2u, 0x80u},
                    {"\xff\x7f", 2u, 0x3fffu},
                    {"\x81\x80\0", 3u, 0x4000u},
                    {"\xff\xff\x7f", 3u, 0x1fffffu},
                    {"\x81\x80\x80\0", 4u, 0x200000u},
                    {"\xff\xff\xff\x7f", 4u, 0xfffffffu}};
    int right = 1;
    for (embed_u32 at = 0u; at < 8u; at += 1u)
    {
        file_begun(&text, 0u, 1u, 96u);
        track_begun(&text);
        bytes_put(&text, numbers[at].bytes, numbers[at].count);
        PUT(&text, "\xb0\7\x64\0\xff\x2f\0");
        track_ended(&text);
        right =
            right && (song_read(&song, &text) == MIDI_READ) && event_is(&song, 0u, numbers[at].value, 0xb0u, 7u, 0x64u);
    }
    check_that(right, "each number of the table of the specification reads");

    // format 2, a chunk of another type between its tracks, and a head of 8 bytes
    file_begun(&text, 2u, 2u, 96u);
    text.bytes[7] = 8u;
    PUT(&text, "\1\2");
    track_begun(&text);
    PUT(&text, "\x10\xc0\1\x10\xff\x2f\0");
    track_ended(&text);
    PUT(&text, "XFIH\0\0\0\3abc");
    track_begun(&text);
    PUT(&text, "\x08\xc0\2\0\xff\x2f\0");
    track_ended(&text);
    check_that((song_read(&song, &text) == MIDI_READ) && event_is(&song, 0u, 16u, 0xc0u, 1u, 0u) &&
                   event_is(&song, 1u, 40u, 0xc0u, 2u, 0u),
               "the tracks of format 2 follow each other, and the read passes over an unknown chunk and a longer head");
}

// the answer for a file of one track with the bytes `bytes`
#define TRACK_ANSWER(bytes_)                                                                                           \
    (file_begun(&text, 0u, 1u, 96u), track_begun(&text), PUT(&text, bytes_), track_ended(&text),                       \
     song_read(&song, &text))

static void damage_checked(void)
{
    MidiText text;
    MidiSong song;
    check_that(TRACK_ANSWER("\0\x3c\x64") == MIDI_DAMAGED, "a data byte with no status before it refuses");
    check_that(TRACK_ANSWER("\0\x90\x3c\x64\0\xf0\1\xf7\0\x3c\0") == MIDI_DAMAGED,
               "an exclusive message ends the running status");
    check_that(TRACK_ANSWER("\0\x90\x3c\x80") == MIDI_DAMAGED, "a data byte with its high bit refuses");
    check_that(TRACK_ANSWER("\0\xf4\0") == MIDI_DAMAGED, "a status that no file has refuses");
    check_that(TRACK_ANSWER("\xff\xff\xff\xff\x7f\xc0\1") == MIDI_DAMAGED, "a number of five bytes refuses");
    check_that(TRACK_ANSWER("\0\xf0\x20\1\2") == MIDI_DAMAGED, "a message longer than its track refuses");
    file_begun(&text, 3u, 0u, 96u);
    check_that(song_read(&song, &text) == MIDI_FORMAT, "a format that the specification does not have refuses");
    file_begun(&text, 0u, 0u, 0u);
    check_that(song_read(&song, &text) == MIDI_DAMAGED, "a division of 0 refuses");

    song_made(&text);
    const embed_u32 whole = text.at;
    int refused = 1;
    for (text.at = 0u; text.at < whole; text.at += 1u)
    {
        refused = refused && (song_read(&song, &text) != MIDI_READ);
    }
    check_that(refused, "a file cut at any byte refuses");

    embed_u32 random = 0x2545f491u;
    int same = 1;
    embed_u32 read = 0u;
    for (embed_u32 file = 0u; file < CHANGED_FILES; file += 1u)
    {
        song_made(&text);
        for (embed_u32 change = 0u; change < 3u; change += 1u)
        {
            random ^= random << 13u;
            random ^= random >> 17u;
            random ^= random << 5u;
            text.bytes[(random >> 8u) % whole] = (embed_u8)random;
        }
        song = (MidiSong){.bytes = text.bytes, .length = text.at};
        const unsigned int counted = midi_counted(&song);
        const embed_u32 count = song.count;
        song.events = s_events;
        same = same && (count <= EVENTS_MOST) && (midi_read(&song) == counted) && (song.count == count);
        read += (counted == MIDI_READ) ? 1u : 0u;
        for (embed_u32 at = 0u; same && (counted == MIDI_READ) && (at < count); at += 1u)
        {
            const MidiEvent *const event = &s_events[at];
            const int outside = (event->status != MIDI_TEMPO) && (((embed_u64)event->at + event->length) > whole);
            same = !outside && (event->time <= song.end) && ((at == 0u) || (event->time >= event[-1].time));
        }
    }
    check_that(same && (read > 100u) && (read < CHANGED_FILES),
               "a file with changed bytes gives one answer from both passes, and its events stay inside it");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    read_checked();
    times_checked();
    forms_checked();
    damage_checked();
    return check_ended();
}

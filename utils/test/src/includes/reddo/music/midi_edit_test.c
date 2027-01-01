// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_edit_test.c: the check of a note put into a MIDI file and taken out of it. Each other byte of the file stays,
// and a running status goes on after the change. A long row of random edits gives the same events as a plain list of
// them
#include "../../../../../../includes/reddo/music/midi_edit.h"
#include "../../../check/check.h"
#include "memoria_operor/memoria_operor.h"

#define FILE_BYTES 65536u
#define EVENTS_MOST 8192u
#define EDITS 6000u
#define KEYS 6u
#define TICKS 4000u
#define NOTES_MOST 600u

static MidiEvent s_events[EVENTS_MOST];
static embed_u8 s_file[2][FILE_BYTES];
static MidiEvent s_list[EVENTS_MOST];
static embed_u32 s_listed;
static embed_u32 s_state = 0x1f2e3d4cu;

static embed_u32 drawn(embed_u32 below)
{
    s_state ^= s_state << 13u;
    s_state ^= s_state >> 17u;
    s_state ^= s_state << 5u;
    return s_state % below;
}

// two tracks: a name and a tempo, and then notes of the channel 1 with a running status around a text
static const char s_song[] = "MThd\0\0\0\6\0\1\0\2\0\x60"
                             "MTrk\0\0\0\x13"
                             "\0\xff\x03\4song"
                             "\0\xff\x51\3\x07\xa1\x20"
                             "\0\xff\x2f\0"
                             "MTrk\0\0\0\x1b"
                             "\0\xc1\x13"
                             "\0\x91\x3c\x64"
                             "\x60\x3c\0"
                             "\0\x40\x50"
                             "\x60\xff\x01\2hi"
                             "\0\x91\x40\0"
                             "\0\xff\x2f\0";
#define SONG_BYTES ((embed_u32)(EMBED_SIZEOF(s_song) - 1u))
// the place of the second track, and that of its first note
#define SECOND_TRACK 41u
#define FIRST_NOTE (SECOND_TRACK + 8u + 3u)

// the events of the `bytes` bytes at `file`, in ticks
static unsigned int song_read(MidiSong *song, const embed_u8 *file, embed_u32 bytes)
{
    *song = (MidiSong){.bytes = file, .length = bytes};
    const unsigned int counted = midi_counted(song);
    if ((counted != MIDI_READ) || (song->count > EVENTS_MOST))
    {
        return counted;
    }
    song->events = s_events;
    return midi_read(song);
}

static int event_is(const MidiSong *song, embed_u32 at, embed_u64 time, embed_u32 status, embed_u32 first,
                    embed_u32 second)
{
    const MidiEvent *const event = &song->events[at];
    return (at < song->count) && (event->time == time) && (event->status == status) && (event->first == first) &&
           (event->second == second);
}

static void note_checked(void)
{
    MidiSong song;
    embed_u32 size = 0u;
    int right = song_read(&song, (const embed_u8 *)s_song, SONG_BYTES) == MIDI_READ;
    check_that(right && (song.count == 6u), "the song of the check reads");
    const MidiNote note = {.channel = 1u, .key = 50u, .velocity = 90u, .tick = 48u, .ticks = 24u};
    right = midi_note_put(&song, &note, s_file[0], FILE_BYTES, &size) == MIDI_READ;
    // both messages have a status, and the release of the old note gets its own, with a delta time of one byte still
    check_that(
        right && (size == (SONG_BYTES + 9u)) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file[0], .other = s_song, .bytes = SECOND_TRACK + 4u) == 0),
        "a note grows its own track alone");
    right = song_read(&song, s_file[0], size) == MIDI_READ;
    check_that(right && (song.count == 8u) && event_is(&song, 3u, 48u, 0x91u, 50u, 90u) &&
                   event_is(&song, 4u, 72u, 0x81u, 50u, 0u) && event_is(&song, 5u, 96u, 0x91u, 60u, 0u) &&
                   event_is(&song, 6u, 96u, 0x91u, 64u, 80u) && event_is(&song, 7u, 192u, 0x91u, 64u, 0u),
               "the note plays between the others, whose running status goes on");
    right = (midi_note_cut(&song, 1u, 50u, 48u, s_file[1], FILE_BYTES, &size) == MIDI_READ) &&
            (song_read(&song, s_file[1], size) == MIDI_READ);
    check_that(right && (song.count == 6u) && (song.end == 192u) && event_is(&song, 2u, 0u, 0x91u, 60u, 100u) &&
                   event_is(&song, 3u, 96u, 0x91u, 60u, 0u),
               "the cut of that note gives the events of the old song");
    check_that((midi_note_cut(&song, 1u, 50u, 48u, s_file[0], FILE_BYTES, &size) == MIDI_NO_NOTE) &&
                   (midi_note_cut(&song, 1u, 60u, 1u, s_file[0], FILE_BYTES, &size) == MIDI_NO_NOTE) &&
                   (midi_note_cut(&song, 2u, 60u, 0u, s_file[0], FILE_BYTES, &size) == MIDI_NO_NOTE),
               "a note that is not there refuses");
}

static void places_checked(void)
{
    MidiSong song;
    embed_u32 size = 0u;
    (void)song_read(&song, (const embed_u8 *)s_song, SONG_BYTES);
    // a delta time of 2 bytes, and the end of the track after the note
    const MidiNote late = {.channel = 1u, .key = 70u, .velocity = 1u, .tick = 5000u, .ticks = 96u};
    int right = (midi_note_put(&song, &late, s_file[0], FILE_BYTES, &size) == MIDI_READ) &&
                (song_read(&song, s_file[0], size) == MIDI_READ);
    check_that(right && (song.end == 5096u) && event_is(&song, 6u, 5000u, 0x91u, 70u, 1u) &&
                   event_is(&song, 7u, 5096u, 0x81u, 70u, 0u),
               "a note past the end makes the track longer");
    (void)song_read(&song, (const embed_u8 *)s_song, SONG_BYTES);
    const MidiNote first = {.channel = 1u, .key = 70u, .velocity = 9u, .tick = 0u, .ticks = 96u};
    right = (midi_note_put(&song, &first, s_file[0], FILE_BYTES, &size) == MIDI_READ) &&
            (song_read(&song, s_file[0], size) == MIDI_READ);
    check_that(right && event_is(&song, 1u, 0u, 0xc1u, 0x13u, 0u) && event_is(&song, 3u, 0u, 0x91u, 70u, 9u) &&
                   event_is(&song, 4u, 96u, 0x81u, 70u, 0u) && event_is(&song, 5u, 96u, 0x91u, 60u, 0u),
               "a note begins after the program of its tick, and it ends before the other events");
    (void)song_read(&song, (const embed_u8 *)s_song, SONG_BYTES);
    const MidiNote other = {.channel = 9u, .key = 36u, .velocity = 9u, .tick = 10u, .ticks = 5u};
    right = (midi_note_put(&song, &other, s_file[0], FILE_BYTES, &size) == MIDI_READ) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file[0], .other = s_song, .bytes = SECOND_TRACK) == 0) &&
            (song_read(&song, s_file[0], size) == MIDI_READ);
    check_that(right && event_is(&song, 3u, 10u, 0x99u, 36u, 9u), "a new channel goes into the last track");
    // the text and the name are long events, and the cut of the first note is before both
    (void)song_read(&song, (const embed_u8 *)s_song, SONG_BYTES);
    right = (midi_note_cut(&song, 1u, 60u, 0u, s_file[0], FILE_BYTES, &size) == MIDI_READ) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file[0] + size - 14u, .other = s_song + SONG_BYTES - 14u,
                        .bytes = 14u) == 0) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file[0] + SECOND_TRACK + 8u,
                        .other = s_song + SECOND_TRACK + 8u, .bytes = FIRST_NOTE - SECOND_TRACK - 8u) == 0) &&
            (song_read(&song, s_file[0], size) == MIDI_READ);
    check_that(right && (song.count == 4u) && event_is(&song, 2u, 96u, 0x91u, 64u, 80u),
               "a text after a cut keeps its bytes, and the next note gets the status back");
}

// the song of the check with `mark` at its tick, written into `out` and read again
static int marked(MidiSong *song, const MidiEvent *mark, embed_u8 *out)
{
    embed_u32 size = 0u;
    return (midi_mark_put(song, mark, out, FILE_BYTES, &size) == MIDI_READ) &&
           (song_read(song, out, size) == MIDI_READ);
}

static void marks_checked(void)
{
    MidiSong song;
    (void)song_read(&song, (const embed_u8 *)s_song, SONG_BYTES);
    // the tempo of the song is there, and only its three bytes change
    const MidiEvent faster = {.status = MIDI_TEMPO, .at = 400000u};
    int right = marked(&song, &faster, s_file[0]);
    check_that(right && (song.length == SONG_BYTES) && (song.count == 6u) &&
                   event_is(&song, 0u, 0u, MIDI_TEMPO, 0u, 0u) && (song.events[0].at == 400000u) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file[0] + SECOND_TRACK, .other = s_song + SECOND_TRACK,
                               .bytes = SONG_BYTES - SECOND_TRACK) == 0),
               "a tempo takes the place of the one at its tick");
    const MidiEvent meter = {.status = MIDI_METER, .first = 6u, .second = 3u};
    right = marked(&song, &meter, s_file[1]);
    // the name of the track is first in the file, and the time signature is after it
    check_that(
        right && (song.length == (SONG_BYTES + 8u)) && (song.count == 7u) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file[1] + 22u, .other = s_song + 22u, .bytes = 8u) == 0) &&
            event_is(&song, 1u, 0u, MIDI_METER, 6u, 3u),
        "a time signature goes after the name of the first track");
    // the first track is over at the tick 0, and its end goes on to the mark
    const MidiEvent late = {.time = 300u, .status = MIDI_TEMPO, .at = 600000u};
    right = marked(&song, &late, s_file[0]);
    check_that(right && (song.count == 8u) && (song.end == 300u) && event_is(&song, 7u, 300u, MIDI_TEMPO, 0u, 0u) &&
                   (song.events[7].at == 600000u),
               "a tempo past the end of its track makes the track longer");

    // one track with notes: the mark goes ahead of the notes of its tick, and the running status comes back
    static const char s_one[] = "MThd\0\0\0\6\0\0\0\1\0\x60"
                                "MTrk\0\0\0\x0d"
                                "\0\x91\x3c\x64"
                                "\x60\x3c\0"
                                "\0\x40\x50"
                                "\x60\x40\0";
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_file[0], .src = s_one, .bytes = EMBED_SIZEOF(s_one) - 1u);
    right = song_read(&song, s_file[0], EMBED_SIZEOF(s_one) - 1u) == MIDI_READ;
    const MidiEvent middle = {.time = 96u, .status = MIDI_METER, .first = 3u, .second = 2u};
    right = right && marked(&song, &middle, s_file[1]);
    check_that(right && (song.count == 5u) && event_is(&song, 1u, 96u, MIDI_METER, 3u, 2u) &&
                   event_is(&song, 2u, 96u, 0x91u, 60u, 0u) && event_is(&song, 3u, 96u, 0x91u, 64u, 80u) &&
                   event_is(&song, 4u, 192u, 0x91u, 64u, 0u),
               "a time signature goes ahead of the notes of its tick, with no end of the track too");

    // each tick of a song gives its quarter notes, and they give the tick again
    embed_u32 wrong = 0u;
    for (embed_u32 division = 1u; division < 2000u; division += 7u)
    {
        song.division = division;
        for (embed_u64 tick = 0ULL; tick < 500ULL; tick += 1ULL)
        {
            wrong += (midi_tick(&song, tick * MIDI_QUARTER / division) == tick) || (division > MIDI_QUARTER) ? 0u : 1u;
            // a place between two ticks goes to the one before it
            const embed_u64 back = midi_tick(&song, tick) * MIDI_QUARTER;
            wrong += (back <= ((tick + 1ULL) * division)) ? 0u : 1u;
        }
    }
    check_that(wrong == 0u, "the quarter notes of a tick give that tick");
    embed_u32 size = 0u;
    song.division = 0xe728u;
    check_that(midi_mark_put(&song, &middle, s_file[0], FILE_BYTES, &size) == MIDI_FORMAT,
               "a song with the time of SMPTE takes no tempo");
}

static void refusals_checked(void)
{
    static const char s_open[] = "MThd\0\0\0\6\0\0\0\1\0\x60"
                                 "MTrk\0\0\0\4"
                                 "\0\x90\x3c\x64";
    static const char s_two[] = "MThd\0\0\0\6\0\2\0\1\0\x60"
                                "MTrk\0\0\0\4"
                                "\0\xff\x2f\0";
    MidiSong song;
    embed_u32 size = 0u;
    const MidiNote note = {.channel = 0u, .key = 50u, .velocity = 90u, .tick = 48u, .ticks = 24u};
    int right = (song_read(&song, (const embed_u8 *)s_open, EMBED_SIZEOF(s_open) - 1u) == MIDI_READ) &&
                (midi_note_put(&song, &note, s_file[0], FILE_BYTES, &size) == MIDI_READ) &&
                (song_read(&song, s_file[0], size) == MIDI_READ);
    check_that(right && (song.count == 3u) && (song.end == 72u), "a track with no end gets one after the note");
    right = (song_read(&song, (const embed_u8 *)s_two, EMBED_SIZEOF(s_two) - 1u) == MIDI_READ) &&
            (midi_note_put(&song, &note, s_file[0], FILE_BYTES, &size) == MIDI_FORMAT) &&
            (midi_note_cut(&song, 0u, 50u, 48u, s_file[0], FILE_BYTES, &size) == MIDI_FORMAT);
    check_that(right, "a file of format 2 takes no edit");
    (void)song_read(&song, (const embed_u8 *)s_song, SONG_BYTES);
    // each room below the size of the file refuses, and the byte after the room stays
    embed_u32 refused = 0u;
    right = 1;
    for (embed_u32 room = 0u; room < (SONG_BYTES + 9u); room += 1u)
    {
        s_file[0][room] = 0xa5u;
        refused += (midi_note_put(&song, &note, s_file[0], room, &size) == MIDI_NO_ROOM) ? 1u : 0u;
        right = right && (s_file[0][room] == 0xa5u);
    }
    check_that(right && (refused == (SONG_BYTES + 9u)),
               "each room that is too small refuses, and nothing goes past it");
    const MidiNote far = {.channel = 1u, .key = 50u, .velocity = 90u, .tick = 1ULL << 30u, .ticks = 24u};
    check_that(midi_note_put(&song, &far, s_file[0], FILE_BYTES, &size) == MIDI_TOO_LONG,
               "a delta time past 28 bits refuses");
}

// the event `event` into the list at the place `at`
static void listed(embed_u32 at, embed_u64 time, embed_u32 status, embed_u32 first, embed_u32 second)
{
    for (embed_u32 each = s_listed; each > at; each -= 1u)
    {
        s_list[each] = s_list[each - 1u];
    }
    s_list[at] =
        (MidiEvent){.time = time, .status = (embed_u8)status, .first = (embed_u8)first, .second = (embed_u8)second};
    s_listed += 1u;
}

static void unlisted(embed_u32 at)
{
    s_listed -= 1u;
    for (embed_u32 each = at; each < s_listed; each += 1u)
    {
        s_list[each] = s_list[each + 1u];
    }
}

// the note into the list, or out of it. The answer of the cut is 0 where the list has no such note
static void note_listed(const MidiNote *note)
{
    embed_u32 at = 0u;
    while ((at < s_listed) && (s_list[at].time <= note->tick))
    {
        at += 1u;
    }
    listed(at, note->tick, 0x90u | note->channel, note->key, note->velocity);
    while ((at < s_listed) && (s_list[at].time < (note->tick + note->ticks)))
    {
        at += 1u;
    }
    listed(at, note->tick + note->ticks, 0x80u | note->channel, note->key, 0u);
}

static int note_unlisted(embed_u32 channel, embed_u32 key, embed_u64 tick)
{
    embed_u32 at = 0u;
    while ((at < s_listed) &&
           ((s_list[at].time != tick) || (s_list[at].status != (0x90u | channel)) || (s_list[at].first != key)))
    {
        at += 1u;
    }
    if (at == s_listed)
    {
        return 0;
    }
    unlisted(at);
    while ((at < s_listed) && ((s_list[at].status != (0x80u | channel)) || (s_list[at].first != key)))
    {
        at += 1u;
    }
    if (at < s_listed)
    {
        unlisted(at);
    }
    return 1;
}

static void random_checked(void)
{
    static const char s_empty[] = "MThd\0\0\0\6\0\0\0\1\0\x60"
                                  "MTrk\0\0\0\4"
                                  "\0\xff\x2f\0";
    embed_u32 size = EMBED_SIZEOF(s_empty) - 1u;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_file[0], .src = s_empty, .bytes = size);
    embed_u32 now = 0u;
    embed_u32 cuts = 0u;
    embed_u32 wrong = 0u;
    for (embed_u32 edit = 0u; (edit < EDITS) && (wrong == 0u); edit += 1u)
    {
        MidiSong song;
        wrong += (song_read(&song, s_file[now], size) == MIDI_READ) ? 0u : 1u;
        wrong += (song.count == s_listed) ? 0u : 1u;
        for (embed_u32 at = 0u; (at < s_listed) && (wrong == 0u); at += 1u)
        {
            wrong +=
                event_is(&song, at, s_list[at].time, s_list[at].status, s_list[at].first, s_list[at].second) ? 0u : 1u;
        }
        const embed_u32 channel = drawn(2u);
        embed_u32 key = 60u + drawn(KEYS);
        embed_u64 tick = drawn(TICKS);
        if ((s_listed > NOTES_MOST) || ((s_listed != 0u) && (drawn(3u) == 0u)))
        {
            // a note of the list most of the time
            const MidiEvent *const event = &s_list[drawn(s_listed)];
            key = event->first;
            tick = event->time;
            const embed_u32 own = event->status & 0x0fu;
            const int there = note_unlisted(own, key, tick);
            const unsigned int answer = midi_note_cut(&song, own, key, tick, s_file[now ^ 1u], FILE_BYTES, &size);
            wrong += (answer == (there ? MIDI_READ : MIDI_NO_NOTE)) ? 0u : 1u;
            now ^= there ? 1u : 0u;
            cuts += there ? 1u : 0u;
        }
        else
        {
            const MidiNote note = {
                .channel = channel, .key = key, .velocity = 1u + drawn(127u), .tick = tick, .ticks = 1u + drawn(300u)};
            note_listed(&note);
            wrong += (midi_note_put(&song, &note, s_file[now ^ 1u], FILE_BYTES, &size) == MIDI_READ) ? 0u : 1u;
            now ^= 1u;
        }
    }
    check_that((wrong == 0u) && (cuts > (EDITS / 8u)), "random edits give the events of a plain list");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    note_checked();
    places_checked();
    marks_checked();
    refusals_checked();
    random_checked();
    return check_ended();
}

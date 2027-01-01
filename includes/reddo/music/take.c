// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// take.c: the keys that a person played, as notes of a song (take.h). A frame goes to the tick that is the nearest, and
// the tempo there comes from the song. Each note goes into the file as midi_edit.h puts one
#include "take.h"

#include "memoria_operor/memoria_operor.h"
#include "midi_edit.h"
#include "platform/platform_pool.h"

#define NOTE_ON 0x90u
#define NOTE_OFF 0x80u
#define KEYS 128u
// a cell of the pool starts at a multiple of that, and a type with a larger one faults there on x86
EMBED_STATIC_ASSERT(EMBED_ALIGNOF(TakeKey) <= MMGR_CARCER_ALIGN, "the keys of a take are in a cell of the pool");

// the first room of a take
#define TAKE_ROOM 256u
// the microseconds of a quarter note before the first tempo of a song, and those of a second
#define TEMPO_AT_START 500000u
#define MICROSECONDS 1000000ULL

// a key that is down, with its velocity from 1 on and its first tick
typedef struct
{
    embed_u32 velocity;
    embed_u64 tick;
} TakeDown;

// The work of take_sung. `plain` is the song with its times in ticks. The tempo from the frame `frame` and the tick
// `tick` on is `micros`, and `at` is the next event to look at.
//
// `song` is the file up to now, in the one or in the other half of `bytes`, each of `room` bytes
typedef struct
{
    const MidiSong *timed;
    MidiSong plain;
    embed_u64 frame;
    embed_u64 tick;
    embed_u32 micros;
    embed_u32 at;
    embed_u32 rate;
    MidiSong song;
    embed_u8 *bytes;
    embed_u32 room;
    embed_u32 half;
    embed_u32 channel;
    embed_u32 notes;
    TakeDown down[KEYS];
} TakeWork;

int take_put(MusicTake *take, const TakeKey *key)
{
    if (take->count == take->room)
    {
        const embed_u32 room = (take->room != 0u) ? (take->room * 2u) : TAKE_ROOM;
        TakeKey *const grown =
            (TakeKey *)g_platform_guard->persistent_buf_alloc((embed_word)room * EMBED_SIZEOF(TakeKey), g_game_owner);
        if (grown == EMBED_NULL)
        {
            return 0;
        }
        if (take->key != EMBED_NULL)
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = grown, .src = take->key,
                       .bytes = (embed_word)take->count * EMBED_SIZEOF(TakeKey));
            g_platform_guard->buf_release(take->key, g_game_owner);
        }
        take->key = grown;
        take->room = room;
    }
    take->key[take->count] = *key;
    take->count += 1u;
    return 1;
}

void take_lifted(MusicTake *take, embed_u32 first)
{
    embed_u32 at = take->count;
    while ((at != 0u) && ((take->key[at - 1u].first != first) || ((take->key[at - 1u].status & 0xf0u) != NOTE_ON)))
    {
        at -= 1u;
    }
    for (; (at != 0u) && (at < take->count); at += 1u)
    {
        take->key[at - 1u] = take->key[at];
    }
    take->count -= (at != 0u) ? 1u : 0u;
}

void take_ended(MusicTake *take)
{
    if (take->key != EMBED_NULL)
    {
        g_platform_guard->buf_release(take->key, g_game_owner);
    }
    *take = (MusicTake){0};
}

// The tick that is the nearest to `frame`. The frames come in their order, and thus the walk over the tempos goes on
static embed_u64 tick_at(TakeWork *work, embed_u64 frame)
{
    while ((work->at < work->timed->count) && (work->timed->events[work->at].time <= frame))
    {
        const MidiEvent *const event = &work->timed->events[work->at];
        if (event->status == MIDI_TEMPO)
        {
            work->frame = event->time;
            work->tick = work->plain.events[work->at].time;
            work->micros = event->at;
        }
        work->at += 1u;
    }
    // a take of a day has 2^32 frames and a division 15 bits, and thus whole microseconds keep the product in 64 bits
    const embed_u64 micros = (frame - work->frame) * MICROSECONDS / work->rate;
    return work->tick + (((micros * work->plain.division) + (work->micros / 2u)) / work->micros);
}

// the note of `key`, which is down, up to the tick `tick`
static unsigned int note_sung(TakeWork *work, embed_u32 key, embed_u64 tick)
{
    TakeDown *const down = &work->down[key];
    const MidiNote note = {.channel = work->channel,
                           .key = key,
                           .velocity = down->velocity,
                           .tick = down->tick,
                           .ticks = (tick > down->tick) ? (tick - down->tick) : 1ULL};
    embed_u8 *const out = work->bytes + ((embed_word)work->half * work->room);
    embed_u32 size = 0u;
    down->velocity = 0u;
    const unsigned int put = midi_note_put(&work->song, &note, out, work->room, &size);
    work->song.bytes = out;
    work->song.length = size;
    work->half ^= 1u;
    work->notes += 1u;
    return put;
}

// the messages of `take` into the song of `work`, and the keys that are still down up to `end`
static unsigned int keys_sung(TakeWork *work, const MusicTake *take, embed_u64 end)
{
    unsigned int put = MIDI_READ;
    for (embed_u32 at = 0u; (put == MIDI_READ) && (at < take->count); at += 1u)
    {
        const TakeKey *const key = &take->key[at];
        const embed_u32 kind = key->status & 0xf0u;
        const int down = (kind == NOTE_ON) && (key->second != 0u);
        if ((!down && (kind != NOTE_ON) && (kind != NOTE_OFF)) || (key->first >= KEYS))
        {
            continue;
        }
        const embed_u64 tick = tick_at(work, key->frame);
        // a key that goes down twice ends its first note there
        put = (work->down[key->first].velocity != 0u) ? note_sung(work, key->first, tick) : put;
        if (down)
        {
            work->down[key->first] = (TakeDown){.velocity = key->second, .tick = tick};
        }
    }
    const embed_u64 last = tick_at(work, end);
    for (embed_u32 key = 0u; (put == MIDI_READ) && (key < KEYS); key += 1u)
    {
        put = (work->down[key].velocity != 0u) ? note_sung(work, key, last) : put;
    }
    return put;
}

unsigned int take_sung(const MusicTake *take, const MidiSong *song, embed_u32 rate, embed_u64 end, embed_u32 channel,
                       TakeSong *out)
{
    *out = (TakeSong){0};
    if (((song->division & 0x8000u) != 0u) || (song->format > 1u))
    {
        return TAKE_NO_NOTES;
    }
    TakeWork work = {.timed = song,
                     .plain = *song,
                     .micros = TEMPO_AT_START,
                     .rate = rate,
                     .song = *song,
                     .room = song->length + ((take->count + 1u) * MIDI_EDIT_ROOM),
                     .channel = channel};
    work.plain.events = (MidiEvent *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)song->count + 1u) * EMBED_SIZEOF(MidiEvent), g_game_owner);
    work.bytes = (embed_u8 *)g_platform_guard->temporary_buf_alloc((embed_word)work.room * 2u, g_game_owner);
    unsigned int answer = TAKE_NO_CELL;
    if ((work.plain.events != EMBED_NULL) && (work.bytes != EMBED_NULL))
    {
        const int sung = (midi_read(&work.plain) == MIDI_READ) && (keys_sung(&work, take, end) == MIDI_READ);
        out->bytes =
            sung ? g_platform_guard->persistent_buf_alloc((embed_word)work.song.length + 1u, g_game_owner) : EMBED_NULL;
        answer = !sung ? TAKE_NO_NOTES : ((out->bytes != EMBED_NULL) ? TAKE_READ : TAKE_NO_CELL);
    }
    if (answer == TAKE_READ)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out->bytes, .src = work.song.bytes, .bytes = work.song.length);
        out->length = work.song.length;
        out->notes = work.notes;
    }
    if (work.bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(work.bytes, g_game_owner);
    }
    if (work.plain.events != EMBED_NULL)
    {
        g_platform_guard->buf_release(work.plain.events, g_game_owner);
    }
    return answer;
}

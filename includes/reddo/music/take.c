// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// take.c: what a person played, as events of a song (take.h). A frame goes to the tick that is the nearest, and the
// tempo there comes from the song. All messages go into the file with one edit of midi_edit.h
#include "take.h"

#include "memoria_operor/memoria_operor.h"
#include "midi_edit.h"
#include "platform/platform_pool.h"

#define NOTE_ON 0x90u
#define NOTE_OFF 0x80u
#define CONTROL 0xb0u
#define PROGRAM 0xc0u
#define PRESSURE 0xd0u
#define WHEEL 0xe0u
#define KEYS 128u
// the controllers of the pedals that hold keys, and the middle of the wheel in its high byte
#define SUSTAIN 64u
#define SOSTENUTO 66u
#define WHEEL_MIDDLE 64u
// the microseconds of a second
#define MICROSECONDS 1000000ULL

// a key that is down, and the tick at which it went down
typedef struct
{
    embed_u32 down;
    embed_u64 tick;
} TakeDown;

// A control that sounds on after a take, as the message that puts it to its rest
typedef struct
{
    embed_u8 status;
    embed_u8 first;
    embed_u8 second;
} TakeRest;

#define RESTS 4u
static const TakeRest s_rest[RESTS] = {
    {CONTROL, SUSTAIN, 0u}, {CONTROL, SOSTENUTO, 0u}, {WHEEL, 0u, WHEEL_MIDDLE}, {PRESSURE, 0u, 0u}};

// The work of take_sung. `plain` is the song with its times in ticks. The tempo from the frame `frame` and the tick
// `tick` on is `micros`, and `at` is the next event to look at.
//
// `put` has the `puts` messages for the file. `away` is 1 for each control of s_rest that is out of its rest
typedef struct
{
    const MidiSong *timed;
    MidiSong plain;
    embed_u64 frame;
    embed_u64 tick;
    embed_u32 micros;
    embed_u32 at;
    embed_u32 rate;
    embed_u32 channel;
    MidiPut *put;
    embed_u32 puts;
    embed_u32 notes;
    embed_u32 away[RESTS];
    TakeDown down[KEYS];
} TakeWork;

embed_u32 take_clock_ms(void)
{
    // the times are differences, and thus 32 bits are enough
    return (embed_u32)(platform_clock_ns() / 1000000ULL);
}

int take_put(MusicTake *take, const TakeKey *key)
{
    if (take->key.element == 0ULL)
    {
        platform_array_begun(&take->key, EMBED_SIZEOF(TakeKey), platform_owner_place(g_game_owner),
                             PLATFORM_TIER_TEMPORARY);
    }
    return platform_array_appended(&take->key, key);
}

void take_lifted(MusicTake *take, embed_u32 kind, embed_u32 first)
{
    // a program, a pressure and a wheel have no number of their own
    const int numbered = kind < PROGRAM;
    TakeKey key;
    unsigned long long at = take->key.count;
    while ((at != 0ULL) && platform_array_read(&take->key, at - 1ULL, &key) &&
           ((numbered && (key.first != first)) || ((key.status & 0xf0u) != kind)))
    {
        at -= 1ULL;
    }
    if (at == 0ULL)
    {
        return;
    }
    for (; platform_array_read(&take->key, at, &key); at += 1ULL)
    {
        (void)platform_array_written(&take->key, at - 1ULL, &key);
    }
    (void)platform_array_counted(&take->key, take->key.count - 1ULL);
}

int take_heard(MusicTake *take, const TakeKey *key)
{
    const embed_u32 kind = key->status & 0xf0u;
    const int keyed = (kind == NOTE_ON) || (kind == NOTE_OFF);
    const int down = (kind == NOTE_ON) && (key->second != 0u);
    if ((key->early != 0u) && !down)
    {
        // a key that came and went before the song is no note of it
        take_lifted(take, keyed ? NOTE_ON : kind, key->first);
        if (keyed)
        {
            return 1;
        }
    }
    return take_put(take, key);
}

void take_ended(MusicTake *take)
{
    platform_array_ended(&take->key);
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

// a message for the file at `tick`
static void message_sung(TakeWork *work, embed_u64 tick, embed_u32 kind, embed_u32 first, embed_u32 second)
{
    // a status is below 256 and a data byte below 128
    work->put[work->puts] = (MidiPut){.tick = tick,
                                      .late = (kind == NOTE_ON) ? 1u : 0u,
                                      .status = (embed_u8)(kind | work->channel),
                                      .first = (embed_u8)first,
                                      .second = (embed_u8)second};
    work->puts += 1u;
}

// the release of `key`, which is down, one tick after its start at the least
static void key_released(TakeWork *work, embed_u32 key, embed_u64 tick)
{
    TakeDown *const own = &work->down[key];
    message_sung(work, (tick > own->tick) ? tick : (own->tick + 1ULL), NOTE_OFF, key, 0u);
    own->down = 0u;
}

// A key that goes down or up at `tick`. One that goes down twice ends its first note there. Two at
// the same tick make a single note
static void key_sung(TakeWork *work, const TakeKey *key, int down, embed_u64 tick)
{
    TakeDown *const own = &work->down[key->first % KEYS];
    if ((own->down != 0u) && !(down && (own->tick == tick)))
    {
        key_released(work, key->first % KEYS, tick);
    }
    if (down && (own->down == 0u))
    {
        message_sung(work, tick, NOTE_ON, key->first, key->second);
        *own = (TakeDown){.down = 1u, .tick = tick};
        work->notes += 1u;
    }
}

// a control at `tick`, with the note whether it is out of its rest
static void control_sung(TakeWork *work, const TakeKey *key, embed_u32 kind, embed_u64 tick)
{
    message_sung(work, tick, kind, key->first, key->second);
    for (embed_u32 at = 0u; at < RESTS; at += 1u)
    {
        const TakeRest *const rest = &s_rest[at];
        if ((rest->status == kind) && ((kind != CONTROL) || (rest->first == key->first)))
        {
            work->away[at] = ((key->first != rest->first) || (key->second != rest->second)) ? 1u : 0u;
        }
    }
}

// the order of two messages by their ticks. The sort keeps two of one tick in the order of the take
static int put_order(const void *left, const void *right)
{
    const MidiPut *const one = left;
    const MidiPut *const other = right;
    return (one->tick < other->tick) ? -1 : (int)(one->tick > other->tick);
}

// the messages of `take` for the file, then the keys and the controls that are still down at `end`
static void take_listed(TakeWork *work, const MusicTake *take, embed_u64 end, MidiPut *scratch)
{
    TakeKey key;
    for (unsigned long long at = 0ULL; platform_array_read(&take->key, at, &key); at += 1ULL)
    {
        const embed_u32 kind = key.status & 0xf0u;
        const embed_u64 tick = tick_at(work, key.frame);
        if ((kind == NOTE_ON) || (kind == NOTE_OFF))
        {
            key_sung(work, &key, (kind == NOTE_ON) && (key.second != 0u), tick);
        }
        else if (kind < MIDI_EXCLUSIVE)
        {
            control_sung(work, &key, kind, tick);
        }
    }
    const embed_u64 last = tick_at(work, end);
    for (embed_u32 each = 0u; each < KEYS; each += 1u)
    {
        if (work->down[each].down != 0u)
        {
            key_released(work, each, last);
        }
    }
    for (embed_u32 at = 0u; at < RESTS; at += 1u)
    {
        if (work->away[at] != 0u)
        {
            message_sung(work, last, s_rest[at].status, s_rest[at].first, s_rest[at].second);
        }
    }
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = work->put, .scratch = scratch, .count = work->puts,
                     .bytes = EMBED_SIZEOF(MidiPut), .order = put_order);
}

static void cell_released(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

unsigned int take_sung(const MusicTake *take, const MidiSong *song, embed_u32 rate, embed_u64 end, embed_u32 channel,
                       TakeSong *out)
{
    *out = (TakeSong){0};
    if (((song->division & 0x8000u) != 0u) || (song->format > 1u))
    {
        return TAKE_NO_NOTES;
    }
    TakeWork work = {.timed = song, .plain = *song, .micros = MIDI_TEMPO_FIRST, .rate = rate, .channel = channel};
    // a message gives two at the most, a release before a key that goes down twice, and each key and control one at the
    // end
    const embed_u32 most = ((embed_u32)take->key.count * 2u) + KEYS + RESTS;
    const embed_u32 room = song->length + (most * MIDI_PUT_ROOM) + MIDI_EDIT_ROOM;
    work.plain.events = (MidiEvent *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)song->count + 1u) * EMBED_SIZEOF(MidiEvent), g_game_owner);
    // the messages, and the scratch of their sort
    work.put =
        (MidiPut *)g_platform_guard->temporary_buf_alloc((embed_word)most * 2u * EMBED_SIZEOF(MidiPut), g_game_owner);
    out->bytes = g_platform_guard->temporary_buf_alloc((embed_word)room, g_game_owner);
    unsigned int answer = TAKE_NO_CELL;
    if ((work.plain.events != EMBED_NULL) && (work.put != EMBED_NULL) && (out->bytes != EMBED_NULL))
    {
        answer = TAKE_NO_NOTES;
        if (midi_read(&work.plain) == MIDI_READ)
        {
            take_listed(&work, take, end, work.put + most);
            answer = (midi_messages_put(song, work.put, work.puts, out->bytes, room, &out->length) == MIDI_READ)
                         ? TAKE_READ
                         : TAKE_NO_NOTES;
        }
    }
    out->notes = work.notes;
    out->messages = work.puts;
    if (answer != TAKE_READ)
    {
        cell_released(out->bytes);
        *out = (TakeSong){0};
    }
    cell_released(work.put);
    cell_released(work.plain.events);
    return answer;
}

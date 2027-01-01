// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_stream.c: the bytes of a MIDI port through a ring into messages (midi_stream.h)
#include "midi_stream.h"
#include "clz/clz.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// The first status of the system. From the next one on, a status can be inside another message
#define STATUS_SYSTEM 0xf0u
#define STATUS_TIME 0xf8u
// the top bit of a byte, which a status has, and that bit in each byte of a word
#define STATUS_BIT 0x80u
#define STATUS_BITS 0x8080808080808080ULL
// the kinds of the two messages of a channel with one byte after their status, without the lowest bit of the kind
#define STATUS_ONE 0xc0u
#define STATUS_ONE_MASK 0xe0u

int midi_stream_joined(MidiStream *stream, embed_u32 place)
{
    stream->place = place;
    stream->at = 0u;
    stream->have = 0u;
    stream->exclusive = 0u;
    stream->status = 0u;
    EMBED_ATOMIC_STORE(&stream->flooded, 0u);
    // Explicit cast gives the ring the pieces as its bytes
    const embed_bool begun =
        EMBED_CALL(anularis.init, AnularisCfg, .ring = &stream->ring, .buf = (embed_u8 *)stream->pieces,
                   .capacity = EMBED_SIZEOF(stream->pieces), .segment_count = MIDI_PIECES);
    EMBED_ATOMIC_STORE(&stream->state, begun ? MIDI_STREAM_JOINED : MIDI_STREAM_FREE);
    return begun;
}

void midi_stream_put(MidiStream *stream, const embed_u8 *bytes, embed_u32 count)
{
    // bytes after a loss would give their keys to a wrong message, and thus none goes in before the other side saw it
    for (embed_u32 done = 0u; (done < count) && (EMBED_ATOMIC_LOAD(&stream->flooded) == 0u);)
    {
        embed_word index = 0u;
        if (!EMBED_CALL(anularis.seg_next, AnularisCfg, .ring = &stream->ring, .out_index = &index))
        {
            EMBED_ATOMIC_STORE(&stream->flooded, 1u);
            return;
        }
        MidiPiece *const piece = &stream->pieces[index];
        piece->count = ((count - done) < MIDI_PIECE_BYTES) ? (count - done) : MIDI_PIECE_BYTES;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = piece->bytes, .src = bytes + done, .bytes = piece->count);
        done += piece->count;
        EMBED_CALL(anularis.seg_publish, AnularisCfg, .ring = &stream->ring);
    }
}

void midi_stream_left(MidiStream *stream)
{
    EMBED_ATOMIC_STORE(&stream->state, MIDI_STREAM_LEFT);
}

// the message that arrives at `stream` thrown away, with its part of the exclusive message of `device`
static void message_lost(MidiDevice *device, MidiStream *stream)
{
    device->speaks = (device->speaks == stream->place) ? 0u : device->speaks;
    stream->status = 0u;
    stream->have = 0u;
    stream->exclusive = 0u;
}

// the count of the bytes at `bytes`, `count` at most, up to the first status, a word at a time
static embed_u32 data_run(const embed_u8 *bytes, embed_u32 count)
{
    for (embed_u32 at = 0u; at < count; at += 8u)
    {
        embed_u64 word = 0ULL;
        const embed_u32 left = count - at;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &word, .src = bytes + at, .bytes = (left < 8u) ? left : 8u);
        word &= STATUS_BITS;
        if (word != 0ULL)
        {
            // the first byte of a word is its lowest one on each system of reddo
            return at + ((embed_u32)EMBED_CALL(clz.trail, ClzCfg, .val = word) >> 3u);
        }
    }
    return count;
}

// The bytes of `piece` from the place of `stream` on, up to one message or one part of an exclusive message. The answer
// is 1 with a whole message in `message`
static int bytes_read(MidiDevice *device, MidiStream *stream, MidiSource *source, const MidiPiece *piece,
                      MidiMessage *message)
{
    const embed_u8 *const bytes = piece->bytes + stream->at;
    const embed_u8 byte = bytes[0];
    if (byte >= STATUS_TIME)
    {
        stream->at += 1u;
        if ((byte == MIDI_SENSING) && (source != EMBED_NULL))
        {
            source->senses = 1u;
        }
        return 0;
    }
    const embed_u32 run = (stream->exclusive != 0u) ? data_run(bytes, piece->count - stream->at) : 0u;
    if (run != 0u)
    {
        stream->at += run;
        if (stream->exclusive == 1u)
        {
            (void)midi_exclusive_put(device, bytes, run);
        }
        return 0;
    }
    if ((byte & STATUS_BIT) != 0u)
    {
        stream->at += 1u;
        // a status ends the message before it. Only the f7 ends an exclusive one whole
        const int whole =
            (stream->exclusive == 1u) && (byte == MIDI_EXCLUSIVE_END) && midi_exclusive_put(device, bytes, 1u);
        message_lost(device, stream);
        if (whole)
        {
            *message =
                (MidiMessage){.status = MIDI_EXCLUSIVE, .bytes = device->exclusive + 1, .length = device->held - 1u};
            return 1;
        }
        stream->status = (byte < STATUS_SYSTEM) ? byte : 0u;
        if (byte == MIDI_EXCLUSIVE)
        {
            // the device has room for the exclusive message of one port at a time
            stream->exclusive = (device->speaks == 0u) ? 1u : 2u;
            if (stream->exclusive == 1u)
            {
                device->speaks = stream->place;
                (void)midi_exclusive_put(device, bytes, 1u);
            }
        }
        return 0;
    }
    stream->at += 1u;
    const int one = (stream->status & STATUS_ONE_MASK) == STATUS_ONE;
    if ((stream->status == 0u) || (!one && (stream->have == 0u)))
    {
        // the first of two bytes waits for the other one, and a byte of no message has no effect
        stream->first = byte;
        stream->have = (stream->status != 0u) ? 1u : 0u;
        return 0;
    }
    *message = (MidiMessage){
        .status = stream->status, .first = one ? byte : stream->first, .second = one ? (embed_u8)0u : byte};
    stream->have = 0u;
    if (source != EMBED_NULL)
    {
        midi_source_told(source, message);
    }
    return 1;
}

// The next message of `stream` into `message`. The answer is 0 where its ring has no more of them
static int stream_read(MidiDevice *device, MidiStream *stream, MidiMessage *message)
{
    for (;;)
    {
        // Both words go before the ring. Each byte that came before them is then in the ring below
        const embed_u32 state = EMBED_ATOMIC_LOAD(&stream->state);
        if (state == MIDI_STREAM_FREE)
        {
            return 0;
        }
        const embed_u32 flooded = EMBED_ATOMIC_LOAD(&stream->flooded);
        embed_word index = 0u;
        if (!EMBED_CALL(anularis.seg_front, AnularisCfg, .ring = &stream->ring, .out_index = &index))
        {
            MidiSource *const source = midi_source_found(device, stream->place);
            if ((state == MIDI_STREAM_LEFT) || (flooded != 0u))
            {
                // the end of a note can be among the lost bytes
                message_lost(device, stream);
                if (source != EMBED_NULL)
                {
                    midi_source_left(device, source);
                }
                EMBED_ATOMIC_STORE(&stream->flooded, 0u);
            }
            if (state == MIDI_STREAM_LEFT)
            {
                EMBED_ATOMIC_STORE(&stream->state, MIDI_STREAM_FREE);
            }
            return 0;
        }
        const MidiPiece *const piece = &stream->pieces[index];
        MidiSource *const source = midi_source_made(device, stream->place);
        while (stream->at < piece->count)
        {
            if (bytes_read(device, stream, source, piece, message))
            {
                return 1;
            }
        }
        if (source != EMBED_NULL)
        {
            source->heard = platform_clock_ns();
        }
        stream->at = 0u;
        EMBED_CALL(anularis.seg_release, AnularisCfg, .ring = &stream->ring);
    }
}

int midi_stream_taken(MidiDevice *device, MidiStream *streams, embed_u32 count, MidiMessage *message)
{
    for (;;)
    {
        if (midi_source_lifted(device, message))
        {
            return 1;
        }
        for (embed_u32 at = 0u; at < count; at += 1u)
        {
            if (stream_read(device, &streams[at], message))
            {
                return 1;
            }
        }
        midi_source_silent(device);
        if (device->lifts == 0u)
        {
            return 0;
        }
    }
}

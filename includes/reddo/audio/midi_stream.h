// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_stream.h: the bytes of a MIDI port on a system that calls the program with them, as Windows does. The thread of
// that call puts them into a ring of MMgr, one ring for each port. The thread that takes the messages reads them from
// there. Thus no call of the system waits, and no lock is between the two.
//
// The bytes are those of a MIDI cable. A message can come in pieces, and one without a status has that of the one
// before it. A status from f8 on can be inside another message
#ifndef MIDI_STREAM_H
#define MIDI_STREAM_H
#include "embed_atomic.h"
#include "memoria_anularis/memoria_anularis.h"
#include "midi_source.h"

// the ports that give their bytes at one time, the bytes of a piece, and the pieces of a ring
#define MIDI_STREAMS 16u
#define MIDI_PIECE_BYTES 60u
#define MIDI_PIECES 128u

typedef struct
{
    embed_u32 count;
    embed_u8 bytes[MIDI_PIECE_BYTES];
} MidiPiece;

// The states of a stream. A free one has no port. The port of a joined one gives bytes. The port of one that left gives
// no more of them, and the stream is free after the take of the last one
#define MIDI_STREAM_FREE 0u
#define MIDI_STREAM_JOINED 1u
#define MIDI_STREAM_LEFT 2u

// A stream, all zeros before its first join. `flooded` is 1 from a put that found no room up to the take of all bytes
// before it. No put has an effect in that time.
//
// The rest is that of the thread that takes: `place` is the number of the port, and `at` is the next byte of the first
// piece. `status` is that of the message that arrives, or 0. `first` is its first byte, where `have` is 1. `exclusive`
// is 1 inside an exclusive message, and 2 inside one that has no room
typedef struct
{
    mmgr_ring ring;
    _Alignas(8) MidiPiece pieces[MIDI_PIECES];
    embed_atomic_u32 state;
    embed_atomic_u32 flooded;
    embed_u32 place;
    embed_u32 at;
    embed_u32 have;
    embed_u32 exclusive;
    embed_u8 status;
    embed_u8 first;
} MidiStream;

// The free stream `stream` joined for a port whose number is `place`, which is not 0 and which no port had before. The
// answer is 0 where the ring does not begin
int midi_stream_joined(MidiStream *stream, embed_u32 place);
// the `count` bytes at `bytes` of the port into `stream`, by the thread of the system
void midi_stream_put(MidiStream *stream, const embed_u8 *bytes, embed_u32 count);
// The port of `stream` went away, and no put comes after this call. The takes then lift its keys
void midi_stream_left(MidiStream *stream);
// midi_device_taken for the `count` streams at `streams`
int midi_stream_taken(MidiDevice *device, MidiStream *streams, embed_u32 count, MidiMessage *message);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_device.h: the MIDI ports of the system, such as those of a keyboard or of a sound module. A program takes the
// messages of some ports and gives messages to others.
//
// Linux has the sequencer of its kernel (linux_midi.c), Windows has the ports of WinMM (windows_midi.c), and macOS has
// those of CoreMIDI (macos_midi.c). Another system has no body, and it has no port there (midi_device.c)
#ifndef MIDI_DEVICE_H
#define MIDI_DEVICE_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "embed_types.h"

// the ports of a list at most, and the bytes of the id and of the name of a port, their ends among them
#define MIDI_PORTS 64u
#define MIDI_PORT_BYTES 128u
// The bytes of one read, and those of an exclusive message at most. A longer one does not arrive
#define MIDI_READ_BYTES 8192u
#define MIDI_EXCLUSIVE_BYTES 4096u
#define MIDI_SOURCE_CHANNELS 16u

// A port of the system: its id, and its name for a person. `gives` is 1 for a port with messages to take, and `takes`
// is 1 for a port that messages go to
typedef struct
{
    char id[MIDI_PORT_BYTES];
    char name[MIDI_PORT_BYTES];
    embed_u32 gives;
    embed_u32 takes;
} MidiPort;

// whether two ids or two names of ports are the same
EMBED_INLINE int midi_text_same(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = MIDI_PORT_BYTES) != 0;
}

// whether `port` has the id `id`, or the name `id`
EMBED_INLINE int midi_port_is(const MidiPort *port, const char *id)
{
    return midi_text_same(port->id, id) || midi_text_same(port->name, id);
}

// A message: that of a channel, with its status and its two bytes, or an exclusive one with the status f0. `bytes` has
// the `length` bytes of an exclusive message after the f0, up to its f7, and they stay there until the next take
typedef struct
{
    embed_u8 status;
    embed_u8 first;
    embed_u8 second;
    const embed_u8 *bytes;
    embed_u32 length;
} MidiMessage;

// What a port that gives messages leaves behind where it goes away. `keys` has a bit for each key that is down, and
// `moved` has one for each channel whose controllers it moved from their rest. `place` is the port. `leaves` is 1 until
// the program took the messages that lift all that.
//
// `senses` is 1 for a port that sends the status fe, its sign of life, and `heard` is the clock at its last message
typedef struct
{
    embed_u32 place;
    embed_u32 moved;
    embed_u32 leaves;
    embed_u32 senses;
    embed_u64 heard;
    embed_u64 keys[MIDI_SOURCE_CHANNELS][2];
} MidiSource;

// The program as a client of the system, all zeros before its open. `read` has the bytes of the last read, `count` of
// them, and `at` is the next one. `exclusive` has the exclusive message that arrives, in pieces where it is long.
// `held` is its bytes up to now, and `lost` is 1 for one that is too long.
//
// `follows` is 1 from midi_device_followed on, and `wanted` has the id of that call. `source` has the ports that gave a
// message, `sources` of them, and `lifts` counts those that go away.
//
// `own` is the id of the port of the program that gives messages, and `hears` is the id of the one that takes them.
// Both are empty on a system where a program has none. Linux has one port for both, and macOS has two.
//
// `speaks` is the place of the stream whose exclusive message arrives (midi_stream.h), or 0. `system` is the record of
// the body of Windows and of macOS
typedef struct
{
    void *system;
    embed_u32 speaks;
    char own[MIDI_PORT_BYTES];
    char hears[MIDI_PORT_BYTES];
    int handle;
    embed_u32 open;
    embed_u32 client;
    embed_u32 at;
    embed_u32 count;
    embed_u32 held;
    embed_u32 lost;
    embed_u32 follows;
    embed_u32 sources;
    embed_u32 lifts;
    char wanted[MIDI_PORT_BYTES];
    MidiSource source[MIDI_PORTS];
    embed_u8 exclusive[MIDI_EXCLUSIVE_BYTES];
    embed_u8 read[MIDI_READ_BYTES];
} MidiDevice;

// The ports of the system into `ports`, MIDI_PORTS at most, without those of this call. The answer is their count
embed_u32 midi_device_listed(MidiPort *ports);
// `device` opened as a client with one port, whose name is that of the program. Another program can join that port too.
// Windows has no such port for a program.
// The answer is 0 on a system with no MIDI
int midi_device_opened(MidiDevice *device);
// The port `id`, which is an id or a name, joined to `device`. `gives` is 1 to take the messages of the port, and 0 to
// give it those of the device. With an empty id, each port that gives messages joins. The answer is 0 for no such port
int midi_device_joined(MidiDevice *device, const char *id, int gives);
// The port `id` joined to `device` to take its messages, as with midi_device_joined. Such a port that comes later joins
// too, while the program takes messages and calls midi_device_watched. The answer is 0 where no such port is there yet
int midi_device_followed(MidiDevice *device, const char *id);
// The ports that came and those that went, on a system that gives no news of them. The thread that opened `device`
// calls it each few milliseconds, as an open of a port can take long. Another thread can take the messages
void midi_device_watched(MidiDevice *device);
// the next message that arrived into `message`, with no wait. The answer is 0 where none is there.
//
// A port can go away with its keys down. The next takes then lift the keys of that port alone, and they reset the
// controllers that it moved. A port that sends the status fe goes away with the silence of its cable too
int midi_device_taken(MidiDevice *device, MidiMessage *message);
// `message` to each port that takes from `device`. The status fe is a sign of life, which the other side does not get
// as a message. The answer is 0 where the system refuses it
int midi_device_given(MidiDevice *device, const MidiMessage *message);
void midi_device_closed(MidiDevice *device);

#endif

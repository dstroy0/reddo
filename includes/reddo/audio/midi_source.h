// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_source.h: what the body of each system does with the messages of a port (midi_device.h). A source is a port that
// gave a message. Its record has the keys that are down and the channels that it moved. The program lifts them where
// the port goes away
#ifndef MIDI_SOURCE_H
#define MIDI_SOURCE_H
#include "midi_device.h"

// the first and the last byte of an exclusive message, and the sign of life of a port
#define MIDI_EXCLUSIVE 0xf0u
#define MIDI_EXCLUSIVE_END 0xf7u
#define MIDI_SENSING 0xfeu

// the source of `device` whose place is `place`, or EMBED_NULL
MidiSource *midi_source_found(MidiDevice *device, embed_u32 place);
// The source at `place`, a new one where it gave no message yet. It is EMBED_NULL past MIDI_PORTS of them
MidiSource *midi_source_made(MidiDevice *device, embed_u32 place);
// `source` goes away, and the next calls of midi_source_lifted lift what it left
void midi_source_left(MidiDevice *device, MidiSource *source);
// what the message `message` of a channel changes of the keys and of the controllers of `source`
void midi_source_told(MidiSource *source, const MidiMessage *message);
// The next message of the sources that go away, into `message`. The answer is 0 where none goes away
int midi_source_lifted(MidiDevice *device, MidiMessage *message);
// The sources that sent the status fe and then were silent for too long go away. The call comes where no message waits,
// and thus the silence is that of the port and not of this program
void midi_source_silent(MidiDevice *device);
// The `count` bytes at `bytes` of an exclusive message after those before them. The answer is 1 where it has its end
int midi_exclusive_put(MidiDevice *device, const embed_u8 *bytes, embed_u32 count);

#endif

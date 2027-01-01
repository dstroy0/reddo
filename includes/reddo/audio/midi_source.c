// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_source.c: the keys and the controllers that each port left moved, and the exclusive message that arrives
// (midi_source.h)
#include "midi_source.h"
#include "clz/clz.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// The controllers that the reset of a channel puts back, which are its wheel, its expression and its pedals. Then the
// messages of its mode
#define CONTROL_WHEEL 1u
#define CONTROL_EXPRESSION 11u
#define CONTROL_PEDAL 64u
#define CONTROL_PEDAL_LAST 67u
#define CONTROL_SOUNDS_OFF 120u
#define CONTROL_RESET 121u
#define CONTROL_NOTES_OFF 123u
// the velocity of a key that goes up, for a keyboard that does not measure it
#define VELOCITY_MIDDLE 64u

// the upper byte of the middle of a bend, where the lower one is 0
#define BEND_REST 64u
// The silence after which a port that sends the status fe is away. It is that of the SC-55, and a port sends one each
// 300 ms
#define SENSING_NS 420000000ULL

MidiSource *midi_source_found(MidiDevice *device, embed_u32 place)
{
    for (embed_u32 at = 0u; at < device->sources; at += 1u)
    {
        if (device->source[at].place == place)
        {
            return &device->source[at];
        }
    }
    return EMBED_NULL;
}

MidiSource *midi_source_made(MidiDevice *device, embed_u32 place)
{
    MidiSource *const found = midi_source_found(device, place);
    if ((found != EMBED_NULL) || (device->sources == MIDI_PORTS))
    {
        return found;
    }
    MidiSource *const made = &device->source[device->sources];
    *made = (MidiSource){.place = place};
    device->sources += 1u;
    return made;
}

void midi_source_left(MidiDevice *device, MidiSource *source)
{
    device->lifts += (source->leaves == 0u) ? 1u : 0u;
    source->leaves = 1u;
}

void midi_source_told(MidiSource *source, const MidiMessage *message)
{
    const embed_u32 channel = message->status & 0x0fu;
    embed_u64 *const keys = &source->keys[channel][message->first >> 6u];
    const embed_u64 key = 1ULL << (message->first & 63u);
    switch (message->status & 0xf0u)
    {
    case 0x80u:
        *keys &= ~key;
        return;
    case 0x90u:
        // a velocity of 0 lifts the key
        *keys = (message->second != 0u) ? (*keys | key) : (*keys & ~key);
        return;
    case 0xb0u:
        if ((message->first == CONTROL_SOUNDS_OFF) || (message->first >= CONTROL_NOTES_OFF))
        {
            source->keys[channel][0] = 0ULL;
            source->keys[channel][1] = 0ULL;
        }
        if (message->first == CONTROL_RESET)
        {
            source->moved &= ~(1u << channel);
        }
        // the expression rests at its top, and the wheel and the pedals rest at 0
        if (((message->first == CONTROL_EXPRESSION) && (message->second != 0x7fu)) ||
            ((message->second != 0u) &&
             ((message->first == CONTROL_WHEEL) ||
              ((message->first >= CONTROL_PEDAL) && (message->first <= CONTROL_PEDAL_LAST)))))
        {
            source->moved |= 1u << channel;
        }
        return;
    case 0xa0u:
        source->moved |= (message->second != 0u) ? (1u << channel) : 0u;
        return;
    case 0xd0u:
        source->moved |= (message->first != 0u) ? (1u << channel) : 0u;
        return;
    case 0xe0u:
        source->moved |= ((message->first != 0u) || (message->second != BEND_REST)) ? (1u << channel) : 0u;
        return;
    default:
        return;
    }
}

// The next message that lifts what `source` left behind, into `message`. The answer is 0 after the last one
static int lift_next(MidiSource *source, MidiMessage *message)
{
    for (embed_u32 at = 0u; at < (MIDI_SOURCE_CHANNELS * 2u); at += 1u)
    {
        embed_u64 *const keys = &source->keys[at >> 1u][at & 1u];
        if (*keys != 0ULL)
        {
            const embed_u32 bit = 63u - (embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = *keys);
            *keys &= ~(1ULL << bit);
            // a channel is below 16 and a key below 128
            *message = (MidiMessage){.status = (embed_u8)(0x80u | (at >> 1u)),
                                     .first = (embed_u8)(((at & 1u) << 6u) | bit),
                                     .second = VELOCITY_MIDDLE};
            return 1;
        }
    }
    if (source->moved == 0u)
    {
        return 0;
    }
    const embed_u32 channel = 63u - (embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = source->moved);
    source->moved &= ~(1u << channel);
    *message = (MidiMessage){.status = (embed_u8)(0xb0u | channel), .first = CONTROL_RESET};
    return 1;
}

// a source with no more messages leaves the table, and its place goes to the last one
int midi_source_lifted(MidiDevice *device, MidiMessage *message)
{
    for (embed_u32 at = 0u; (device->lifts != 0u) && (at < device->sources);)
    {
        MidiSource *const source = &device->source[at];
        if (source->leaves == 0u)
        {
            at += 1u;
            continue;
        }
        if (lift_next(source, message))
        {
            return 1;
        }
        device->lifts -= 1u;
        device->sources -= 1u;
        *source = device->source[device->sources];
    }
    return 0;
}

void midi_source_silent(MidiDevice *device)
{
    for (embed_u32 at = 0u; at < device->sources; at += 1u)
    {
        MidiSource *const source = &device->source[at];
        if ((source->senses != 0u) && ((platform_clock_ns() - source->heard) > SENSING_NS))
        {
            midi_source_left(device, source);
        }
    }
}

int midi_exclusive_put(MidiDevice *device, const embed_u8 *bytes, embed_u32 count)
{
    if (count == 0u)
    {
        return 0;
    }
    if (bytes[0] == MIDI_EXCLUSIVE)
    {
        device->held = 0u;
        device->lost = 0u;
    }
    device->lost = ((device->lost != 0u) || (count > (MIDI_EXCLUSIVE_BYTES - device->held))) ? 1u : 0u;
    if (device->lost == 0u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = device->exclusive + device->held, .src = bytes, .bytes = count);
        device->held += count;
    }
    return (device->lost == 0u) && (bytes[count - 1u] == MIDI_EXCLUSIVE_END) &&
           (device->exclusive[0] == MIDI_EXCLUSIVE);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// linux_midi.c: the MIDI ports of Linux (midi_device.h), which are those of the sequencer of ALSA in the kernel. The
// layouts and the numbers are those of asequencer.h of Linux, with no library.
//
// Each keyboard and each sound module is a client of the sequencer, and so is each program that opens it. A client has
// ports, and the kernel joins two of them. An event has one size for all messages. An exclusive message has its bytes
// after its event, and they fill whole events in a read.
//
// The kernel hands each event on at once, as no queue has it
#if defined(__linux__)
#include "cellularum_laboro/cellularum_laboro.h"
#include "clz/clz.h"
#include "linux_sound_server.h"
#include "memoria_operor/memoria_operor.h"
#include "midi_device.h"
#include "platform/platform.h"
#include "platform/posix/posix_kernel.h"

#define SEQUENCER_PATH "/dev/snd/seq"
#define SEQUENCER_NAME_BYTES 64u

// the types of the events that are a message
#define EVENT_NOTE_ON 6u
#define EVENT_NOTE_OFF 7u
#define EVENT_KEY_PRESSURE 8u
#define EVENT_CONTROL 10u
#define EVENT_PROGRAM 11u
#define EVENT_PRESSURE 12u
#define EVENT_BEND 13u
#define EVENT_SENSING 42u
#define EVENT_EXCLUSIVE 130u
// the news of the kernel: a port that came, and a port that no longer gives to another one
#define EVENT_PORT_CAME 63u
#define EVENT_PORT_LEFT 67u
// the flag of an event with bytes after it, and the bits of the count of those bytes that are no flag
#define EVENT_VARIABLE 4u
#define EVENT_LENGTH 0x3fffffffu
// the queue of an event that goes on at once, and the client that means each port that joined
#define QUEUE_DIRECT 253u
#define CLIENT_JOINED 254u
// the client of the kernel itself, which has the clock and the news of the ports and no message
#define CLIENT_SYSTEM 0
#define PORT_NEWS 1u

// what a port lets another client do: take and give, and join for the one and for the other. The last one is a port of
// both ways
#define PORT_GIVES 0x01u
#define PORT_TAKES 0x02u
#define PORT_BOTH 0x10u
#define PORT_JOIN_GIVES 0x20u
#define PORT_JOIN_TAKES 0x40u
// the types of the port of a program that plays MIDI
#define PORT_MIDI 0x02u
#define PORT_PROGRAM 0x100000u
#define MIDI_CHANNELS 16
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

// the middle of a bend, which the kernel has as 0
#define BEND_MIDDLE 8192
// the upper byte of that middle in a message, where the lower one is 0
#define BEND_REST 64u
#define EXCLUSIVE_BEGINS 0xf0u
#define EXCLUSIVE_ENDS 0xf7u
#define SENSING 0xfeu
// The silence after which a port that sends the status fe is away. It is that of the SC-55, and a port sends one each
// 300 ms
#define SENSING_NS 420000000ULL

typedef struct
{
    embed_u8 client;
    embed_u8 port;
} SequencerPlace;

// An event. `data` is the channel, the key and the velocity of a note, each in a byte. For a controller, it is the
// channel in a byte, and then the number and the value as words. For an exclusive message, it is the count of its bytes
typedef struct
{
    embed_u8 type;
    embed_u8 flags;
    embed_u8 tag;
    embed_u8 queue;
    embed_u32 time[2];
    SequencerPlace from;
    SequencerPlace to;
    union {
        embed_u8 note[12];
        embed_u32 word[3];
    } data;
} SequencerEvent;
EMBED_STATIC_ASSERT(EMBED_SIZEOF(SequencerEvent) == 28u, "the event of asequencer.h has 28 bytes");

typedef struct
{
    int client;
    int type;
    char name[SEQUENCER_NAME_BYTES];
    embed_u32 rest[29];
} SequencerClient;
EMBED_STATIC_ASSERT(EMBED_SIZEOF(SequencerClient) == 188u, "the client of asequencer.h has 188 bytes");

typedef struct
{
    SequencerPlace place;
    char name[SEQUENCER_NAME_BYTES];
    embed_u32 can;
    embed_u32 type;
    int channels;
    int voices[2];
    int used[2];
    void *kernel;
    embed_u32 flags;
    embed_u8 rest[60];
} SequencerPort;
EMBED_STATIC_ASSERT(EMBED_SIZEOF(SequencerPort) == 168u, "the port of asequencer.h has 168 bytes");

typedef struct
{
    SequencerPlace from;
    SequencerPlace to;
    embed_u32 voices;
    embed_u32 flags;
    embed_u32 rest[17];
} SequencerJoin;
EMBED_STATIC_ASSERT(EMBED_SIZEOF(SequencerJoin) == 80u, "the join of asequencer.h has 80 bytes");

// what a client throws away: `mode` has the bit 0 for the events that wait for its read
typedef struct
{
    embed_u32 mode;
    embed_u32 rest[15];
} SequencerRemove;
EMBED_STATIC_ASSERT(EMBED_SIZEOF(SequencerRemove) == 64u, "the removal of asequencer.h has 64 bytes");

// The ioctls of the sequencer. Each has a direction, type 'S', a number and the bytes of its argument
#define SEQUENCER_IOCTL(direction_, number_, type_)                                                                    \
    (((unsigned long)(direction_) << 30u) | ((unsigned long)EMBED_SIZEOF(type_) << 16u) | (0x53ul << 8u) |             \
     (unsigned long)(number_))
#define SEQUENCER_CLIENT SEQUENCER_IOCTL(2u, 0x01u, int)
#define SEQUENCER_CLIENT_READ SEQUENCER_IOCTL(3u, 0x10u, SequencerClient)
#define SEQUENCER_CLIENT_SET SEQUENCER_IOCTL(1u, 0x11u, SequencerClient)
#define SEQUENCER_PORT_MADE SEQUENCER_IOCTL(3u, 0x20u, SequencerPort)
#define SEQUENCER_JOINED SEQUENCER_IOCTL(1u, 0x30u, SequencerJoin)
#define SEQUENCER_REMOVED SEQUENCER_IOCTL(1u, 0x4eu, SequencerRemove)
#define SEQUENCER_CLIENT_NEXT SEQUENCER_IOCTL(3u, 0x51u, SequencerClient)
#define SEQUENCER_PORT_NEXT SEQUENCER_IOCTL(3u, 0x52u, SequencerPort)
#define REMOVE_ARRIVED 1u

// a walk over the ports of the system: the client and the port that it is at
typedef struct
{
    int handle;
    SequencerClient client;
    SequencerPort port;
    int inside;
} PortWalk;

static PortWalk walk_begun(int handle)
{
    return (PortWalk){.handle = handle, .client = {.client = -1}};
}

// The next port of `walk` that another client can join. The answer is 0 after the last one
static int walk_next(PortWalk *walk)
{
    for (;;)
    {
        while (walk->inside && (kernel_ioctl(walk->handle, SEQUENCER_PORT_NEXT, &walk->port) >= 0))
        {
            if ((walk->port.can & (PORT_JOIN_GIVES | PORT_JOIN_TAKES)) != 0u)
            {
                return 1;
            }
        }
        if (kernel_ioctl(walk->handle, SEQUENCER_CLIENT_NEXT, &walk->client) < 0)
        {
            return 0;
        }
        walk->inside = walk->client.client != CLIENT_SYSTEM;
        // The number of a client is below 192. The walk of its ports starts at the one after 255, which wraps to 0
        walk->port = (SequencerPort){.place = {(embed_u8)walk->client.client, 255u}};
    }
}

static int walk_gives(const PortWalk *walk)
{
    const embed_u32 both = PORT_GIVES | PORT_JOIN_GIVES;
    return (walk->port.can & both) == both;
}

static int walk_takes(const PortWalk *walk)
{
    const embed_u32 both = PORT_TAKES | PORT_JOIN_TAKES;
    return (walk->port.can & both) == both;
}

// the id of the port of `walk` into `out`, its two numbers as aconnect of ALSA has them
static void walk_id(const PortWalk *walk, char *out)
{
    VerbaLinea line = mmgr_line_over(out, MIDI_PORT_BYTES);
    mmgr_line_decimal(&line, walk->port.place.client, 1u);
    mmgr_line_ch(&line, ':');
    mmgr_line_decimal(&line, walk->port.place.port, 1u);
    (void)mmgr_line_finish(&line);
}

embed_u32 midi_device_listed(MidiPort *ports)
{
    const int handle = kernel_open(SEQUENCER_PATH, KERNEL_O_RDWR | KERNEL_O_CLOEXEC, 0);
    if (handle < 0)
    {
        return 0u;
    }
    embed_u32 count = 0u;
    PortWalk walk = walk_begun(handle);
    // the client of this call has no port, and thus it is not in its own list
    while ((count < MIDI_PORTS) && walk_next(&walk))
    {
        MidiPort *const port = &ports[count];
        *port = (MidiPort){.gives = walk_gives(&walk) ? 1u : 0u, .takes = walk_takes(&walk) ? 1u : 0u};
        walk_id(&walk, port->id);
        // the name of the kernel has its end inside its bytes
        (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = port->name, .src = walk.port.name,
                         .cap = SEQUENCER_NAME_BYTES);
        count += ((port->gives | port->takes) != 0u) ? 1u : 0u;
    }
    (void)kernel_close(handle);
    return count;
}

int midi_device_opened(MidiDevice *device)
{
    *device = (MidiDevice){.handle = kernel_open(SEQUENCER_PATH, KERNEL_O_RDWR | KERNEL_O_CLOEXEC, 0)};
    if (device->handle < 0)
    {
        return 0;
    }
    char name[AUDIO_OUTPUT_BYTES];
    sound_program_named(name);
    SequencerClient client = {0};
    int whole = kernel_ioctl(device->handle, SEQUENCER_CLIENT, &client.client) >= 0;
    whole = whole && (kernel_ioctl(device->handle, SEQUENCER_CLIENT_READ, &client) >= 0);
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = client.name, .src = name, .cap = SEQUENCER_NAME_BYTES);
    whole = whole && (kernel_ioctl(device->handle, SEQUENCER_CLIENT_SET, &client) >= 0);
    // the port gets the number 0, as it is the first one of its client
    SequencerPort port = {.place = {(embed_u8)client.client, 0u},
                          .can = PORT_GIVES | PORT_TAKES | PORT_BOTH | PORT_JOIN_GIVES | PORT_JOIN_TAKES,
                          .type = PORT_MIDI | PORT_PROGRAM,
                          .channels = MIDI_CHANNELS};
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = port.name, .src = name, .cap = SEQUENCER_NAME_BYTES);
    whole = whole && (kernel_ioctl(device->handle, SEQUENCER_PORT_MADE, &port) >= 0);
    // the number of a client is at 0 or above
    device->client = (embed_u32)client.client;
    device->open = 1u;
    if (!whole)
    {
        midi_device_closed(device);
    }
    return whole;
}

static int text_same(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = MIDI_PORT_BYTES) != 0;
}

// midi_device_joined, for the port at `place` alone where it is not EMBED_NULL
static int ports_joined(MidiDevice *device, const char *id, int gives, const SequencerPlace *place)
{
    int joined = 0;
    const int each = id[0] == '\0';
    PortWalk walk = walk_begun(device->handle);
    while ((each || !joined) && walk_next(&walk))
    {
        char own[MIDI_PORT_BYTES];
        walk_id(&walk, own);
        const int other = (place != EMBED_NULL) &&
                          ((walk.port.place.client != place->client) || (walk.port.place.port != place->port));
        const int able = !other && (gives ? walk_gives(&walk) : walk_takes(&walk));
        if ((walk.port.place.client == device->client) || !able ||
            (!each && !text_same(own, id) && !text_same(walk.port.name, id)))
        {
            continue;
        }
        const SequencerPlace here = {(embed_u8)device->client, 0u};
        SequencerJoin join = {.from = gives ? walk.port.place : here, .to = gives ? here : walk.port.place};
        joined = (kernel_ioctl(device->handle, SEQUENCER_JOINED, &join) >= 0) || joined;
    }
    return joined;
}

int midi_device_joined(MidiDevice *device, const char *id, int gives)
{
    return ports_joined(device, id, gives, EMBED_NULL);
}

int midi_device_followed(MidiDevice *device, const char *id)
{
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = device->wanted, .src = id, .cap = MIDI_PORT_BYTES);
    // The news come before the walk. A port that comes between the two joins at its news, and a second join of a port
    // that is there changes nothing
    const SequencerJoin news = {.from = {CLIENT_SYSTEM, PORT_NEWS}, .to = {(embed_u8)device->client, 0u}};
    device->follows = (kernel_ioctl(device->handle, SEQUENCER_JOINED, &news) >= 0) ? 1u : 0u;
    return ports_joined(device, device->wanted, 1, EMBED_NULL);
}

// the source of `device` at `place`, or EMBED_NULL
static MidiSource *source_found(MidiDevice *device, SequencerPlace place)
{
    const embed_u32 wanted = ((embed_u32)place.client << 8u) | place.port;
    for (embed_u32 at = 0u; at < device->sources; at += 1u)
    {
        if (device->source[at].place == wanted)
        {
            return &device->source[at];
        }
    }
    return EMBED_NULL;
}

// The source at `place`, a new one where it gave no message yet. It is EMBED_NULL past MIDI_PORTS of them
static MidiSource *source_made(MidiDevice *device, SequencerPlace place)
{
    MidiSource *const found = source_found(device, place);
    if ((found != EMBED_NULL) || (device->sources == MIDI_PORTS))
    {
        return found;
    }
    MidiSource *const made = &device->source[device->sources];
    *made = (MidiSource){.place = ((embed_u32)place.client << 8u) | place.port};
    device->sources += 1u;
    return made;
}

static void source_left(MidiDevice *device, MidiSource *source)
{
    device->lifts += (source->leaves == 0u) ? 1u : 0u;
    source->leaves = 1u;
}

// what the message `message` of a channel changes of the keys and of the controllers of `source`
static void source_told(MidiSource *source, const MidiMessage *message)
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

// The next message of the sources that go away, into `message`. One with no more of them leaves the table, and its
// place goes to the last one. The answer is 0 where none goes away
static int lifted(MidiDevice *device, MidiMessage *message)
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

// The sources that sent the status fe and then were silent for too long go away. No event waits at this call, and thus
// the silence is that of the port and not of this program
static void silent_left(MidiDevice *device)
{
    for (embed_u32 at = 0u; at < device->sources; at += 1u)
    {
        MidiSource *const source = &device->source[at];
        if ((source->senses != 0u) && ((platform_clock_ns() - source->heard) > SENSING_NS))
        {
            source_left(device, source);
        }
    }
}

// the news `event` of the kernel: a port that came joins, and one that left goes away
static void news_taken(MidiDevice *device, const SequencerEvent *event)
{
    const embed_u8 *const told = event->data.note;
    const SequencerPlace place = {told[0], told[1]};
    if ((event->type == EVENT_PORT_CAME) && (device->follows != 0u))
    {
        (void)ports_joined(device, device->wanted, 1, &place);
    }
    // the news has the port that gave, and then the one that took
    MidiSource *const source = source_found(device, place);
    if ((event->type == EVENT_PORT_LEFT) && (told[2] == device->client) && (source != EMBED_NULL))
    {
        source_left(device, source);
    }
}

// The kernel threw away events that this program did not take in time. An end of a note can be among them, and so can a
// port that came. Thus each key goes up, and the ports join again
static void events_lost(MidiDevice *device)
{
    for (embed_u32 at = 0u; at < device->sources; at += 1u)
    {
        source_left(device, &device->source[at]);
    }
    if (device->follows != 0u)
    {
        (void)ports_joined(device, device->wanted, 1, EMBED_NULL);
    }
}

// The events that wait, read into `device`. An event that does not fit there would stop each later one, and the kernel
// throws it away with those that wait
static int events_read(MidiDevice *device)
{
    KernelWait wait = {.fd = device->handle, .events = KERNEL_POLLIN};
    if ((kernel_poll(&wait, 1u, 0) <= 0) || ((wait.revents & KERNEL_POLLIN) == 0))
    {
        return 0;
    }
    const kernel_ssize got = kernel_read(device->handle, device->read, MIDI_READ_BYTES);
    const int error = (got < 0) ? kernel_error_last() : 0;
    device->at = 0u;
    // a read is at most MIDI_READ_BYTES
    device->count = (got > 0) ? (embed_u32)got : 0u;
    if (error == KERNEL_EAGAIN)
    {
        SequencerRemove remove = {.mode = REMOVE_ARRIVED};
        (void)kernel_ioctl(device->handle, SEQUENCER_REMOVED, &remove);
        events_lost(device);
    }
    if (error == KERNEL_ENOSPC)
    {
        events_lost(device);
    }
    return device->count != 0u;
}

// the `count` bytes at `bytes` of an exclusive message onto those before them. The answer is 1 where it has its end
static int exclusive_put(MidiDevice *device, const embed_u8 *bytes, embed_u32 count)
{
    if (count == 0u)
    {
        return 0;
    }
    if (bytes[0] == EXCLUSIVE_BEGINS)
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
    return (device->lost == 0u) && (bytes[count - 1u] == EXCLUSIVE_ENDS) && (device->exclusive[0] == EXCLUSIVE_BEGINS);
}

// the low seven bits of `value`, as a byte of a message
static embed_u8 seven(embed_u32 value)
{
    return (embed_u8)(value & 0x7fu);
}

// the message of a channel that `event` has, into `message`. The answer is 0 for an event of another type
static int event_told(const SequencerEvent *event, MidiMessage *message)
{
    const embed_u8 *const note = event->data.note;
    const embed_u8 channel = note[0] & 0x0fu;
    const embed_u32 number = event->data.word[1];
    const embed_u32 value = event->data.word[2];
    // the bend of the kernel has a sign, and the sum has its middle at 8192
    const embed_u32 bend = value + BEND_MIDDLE;
    switch (event->type)
    {
    case EVENT_NOTE_ON:
        *message = (MidiMessage){.status = 0x90u | channel, .first = seven(note[1]), .second = seven(note[2])};
        return 1;
    case EVENT_NOTE_OFF:
        *message = (MidiMessage){.status = 0x80u | channel, .first = seven(note[1]), .second = seven(note[2])};
        return 1;
    case EVENT_KEY_PRESSURE:
        *message = (MidiMessage){.status = 0xa0u | channel, .first = seven(note[1]), .second = seven(note[2])};
        return 1;
    case EVENT_CONTROL:
        *message = (MidiMessage){.status = 0xb0u | channel, .first = seven(number), .second = seven(value)};
        return 1;
    case EVENT_PROGRAM:
        *message = (MidiMessage){.status = 0xc0u | channel, .first = seven(value)};
        return 1;
    case EVENT_PRESSURE:
        *message = (MidiMessage){.status = 0xd0u | channel, .first = seven(value)};
        return 1;
    case EVENT_BEND:
        *message = (MidiMessage){.status = 0xe0u | channel, .first = seven(bend), .second = seven(bend >> 7u)};
        return 1;
    default:
        return 0;
    }
}

int midi_device_taken(MidiDevice *device, MidiMessage *message)
{
    while (device->open != 0u)
    {
        if (lifted(device, message))
        {
            return 1;
        }
        if ((device->at >= device->count) && !events_read(device))
        {
            silent_left(device);
            if (device->lifts == 0u)
            {
                return 0;
            }
            continue;
        }
        // a read has whole events, and each of them starts at a multiple of 28 bytes
        SequencerEvent event;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &event, .src = device->read + device->at,
                   .bytes = EMBED_SIZEOF(event));
        device->at += (embed_u32)EMBED_SIZEOF(event);
        if (event.from.client == CLIENT_SYSTEM)
        {
            news_taken(device, &event);
            continue;
        }
        MidiSource *const source = source_made(device, event.from);
        if (source != EMBED_NULL)
        {
            source->senses |= (event.type == EVENT_SENSING) ? 1u : 0u;
            source->heard = (source->senses != 0u) ? platform_clock_ns() : 0ULL;
        }
        if ((event.flags & EVENT_VARIABLE) == 0u)
        {
            if (event_told(&event, message))
            {
                if (source != EMBED_NULL)
                {
                    source_told(source, message);
                }
                return 1;
            }
            continue;
        }
        const embed_u32 left = device->count - device->at;
        const embed_u32 told = event.data.word[0] & EVENT_LENGTH;
        const embed_u32 count = (told < left) ? told : left;
        const embed_u8 *const bytes = device->read + device->at;
        // the bytes fill whole events
        const embed_u32 size = (embed_u32)EMBED_SIZEOF(event);
        const embed_u32 filled = ((count + size - 1u) / size) * size;
        device->at += (filled < left) ? filled : left;
        if ((event.type == EVENT_EXCLUSIVE) && exclusive_put(device, bytes, count))
        {
            *message =
                (MidiMessage){.status = EXCLUSIVE_BEGINS, .bytes = device->exclusive + 1, .length = device->held - 1u};
            return 1;
        }
    }
    return 0;
}

// the event of the message of a channel `message`
static SequencerEvent event_of(const MidiMessage *message)
{
    static const embed_u8 s_types[8] = {EVENT_NOTE_OFF, EVENT_NOTE_ON,  EVENT_KEY_PRESSURE, EVENT_CONTROL,
                                        EVENT_PROGRAM,  EVENT_PRESSURE, EVENT_BEND,         0u};
    SequencerEvent event = {
        .type = s_types[(message->status >> 4u) & 7u], .queue = QUEUE_DIRECT, .to = {CLIENT_JOINED, 0u}};
    event.data.note[0] = message->status & 0x0fu;
    if (message->status == SENSING)
    {
        event.type = EVENT_SENSING;
        return event;
    }
    if (event.type <= EVENT_KEY_PRESSURE)
    {
        event.data.note[1] = message->first;
        event.data.note[2] = message->second;
        return event;
    }
    event.data.word[1] = (event.type == EVENT_CONTROL) ? message->first : 0u;
    event.data.word[2] = (event.type == EVENT_CONTROL) ? message->second : message->first;
    if (event.type == EVENT_BEND)
    {
        // a bend below its middle is below 0, as the kernel reads the word with a sign
        event.data.word[2] = ((embed_u32)message->first | ((embed_u32)message->second << 7u)) - BEND_MIDDLE;
    }
    return event;
}

int midi_device_given(MidiDevice *device, const MidiMessage *message)
{
    if ((device->open == 0u) || (message->status < 0x80u) || (message->length >= MIDI_EXCLUSIVE_BYTES))
    {
        return 0;
    }
    if (message->status != EXCLUSIVE_BEGINS)
    {
        const SequencerEvent event = event_of(message);
        return (event.type != 0u) &&
               (kernel_write(device->handle, &event, EMBED_SIZEOF(event)) == (kernel_ssize)EMBED_SIZEOF(event));
    }
    // the event of an exclusive message, and its bytes right after it
    embed_u8 bytes[EMBED_SIZEOF(SequencerEvent) + MIDI_EXCLUSIVE_BYTES];
    SequencerEvent event = {.type = EVENT_EXCLUSIVE,
                            .flags = EVENT_VARIABLE,
                            .queue = QUEUE_DIRECT,
                            .to = {CLIENT_JOINED, 0u},
                            .data = {.word = {message->length + 1u}}};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = bytes, .src = &event, .bytes = EMBED_SIZEOF(event));
    bytes[EMBED_SIZEOF(event)] = EXCLUSIVE_BEGINS;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = bytes + EMBED_SIZEOF(event) + 1u, .src = message->bytes,
               .bytes = message->length);
    const embed_word size = EMBED_SIZEOF(event) + 1u + message->length;
    // the size is far below 2^31
    return kernel_write(device->handle, bytes, size) == (kernel_ssize)size;
}

void midi_device_closed(MidiDevice *device)
{
    if (device->open != 0u)
    {
        (void)kernel_close(device->handle);
        device->open = 0u;
    }
}
#endif

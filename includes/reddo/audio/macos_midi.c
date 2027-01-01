// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// macos_midi.c: the MIDI ports of macOS (midi_device.h), which are the endpoints of CoreMIDI. A source gives messages,
// and a destination takes them. The program has one of each for other programs to join.
//
// A thread of CoreMIDI calls the program with the packets of a port, and their bytes go into the stream of that port
// (midi_stream.h). The thread that made the first client has a run loop, and the news of the ports
// arrive there. midi_device_watched turns that loop
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <CoreMIDI/CoreMIDI.h>
#include <mach/mach_time.h>

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "midi_stream.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

// the devices of a program that are open at one time
#define MACOS_DEVICES 8u
// the time between two looks at the list of the ports with no news
#define LOOK_NS 500000000ULL
// the bytes of a packet list past those of its one message
#define PACKET_ROOM 64u
// the stream of the destination of the program, which other programs give to
#define STREAM_OWN 0u

// The record of a device. A stream past STREAM_OWN has the source `source` at the same place, or 0. `joined` has the
// number of its port, or 0, and a call of CoreMIDI has that number and not the stream. Thus a late call for a port that
// left does not reach the next port of the stream. `places` counts those numbers.
//
// `gives` and `takes` are the source and the destination of the program. `looked` is the clock at the last look at the
// list, and `seen` is the count of the news up to then
typedef struct
{
    MidiStream stream[MIDI_STREAMS];
    MIDIEndpointRef source[MIDI_STREAMS];
    embed_atomic_u32 joined[MIDI_STREAMS];
    MIDIEndpointRef output[MIDI_STREAMS];
    embed_u32 outputs;
    MIDIPortRef in;
    MIDIPortRef out;
    MIDIEndpointRef gives;
    MIDIEndpointRef takes;
    embed_u32 places;
    embed_u32 seen;
    embed_u64 looked;
    _Alignas(8) embed_u8 packets[MIDI_EXCLUSIVE_BYTES + PACKET_ROOM];
    embed_u8 sent[MIDI_EXCLUSIVE_BYTES];
} MacosMidi;

// The client of the program, which lives up to the end of the program. The server of CoreMIDI can end with the last
// client, and no later one begins then. `news` counts the changes of the ports.
//
// `device` has the records that are open, and `calls` counts the calls of CoreMIDI that run. A call looks for its
// record there. Thus a record goes back to the pool after the last call that could read it
static struct
{
    MIDIClientRef client;
    embed_atomic_u32 news;
    embed_atomic_u32 calls;
    embed_atomic_word device[MACOS_DEVICES];
} s_midi;

static int text_same(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = MIDI_PORT_BYTES) != 0;
}

static void news_heard(const MIDINotification *message, void *context)
{
    (void)message;
    (void)context;
    (void)EMBED_ATOMIC_ADD_32(&s_midi.news, 1u);
}

// the place of the record `record` in the table, or MACOS_DEVICES
static embed_u32 device_place(const void *record)
{
    embed_u32 at = 0u;
    // Explicit cast compares the address as the word of the table
    while ((at < MACOS_DEVICES) && (EMBED_ATOMIC_LOAD(&s_midi.device[at]) != (embed_word)record))
    {
        at += 1u;
    }
    return at;
}

// Waits for the calls of CoreMIDI that run. The caller took an entry out of a table before, and no call after this one
// finds it
static void calls_ended(void)
{
    EMBED_ATOMIC_ORDERED();
    while (EMBED_ATOMIC_LOAD(&s_midi.calls) != 0u)
    {
        platform_paused(1u);
    }
}

// The call of CoreMIDI with the packets of a port. `context` is the record of the device, and `port` is the number of
// the port as an address, or EMBED_NULL for the destination of the program
static void packets_heard(const MIDIPacketList *list, void *context, void *port)
{
    (void)EMBED_ATOMIC_ADD_32(&s_midi.calls, 1u);
    // the count goes before the looks at the tables, and calls_ended has the other order
    EMBED_ATOMIC_ORDERED();
    if (device_place(context) != MACOS_DEVICES)
    {
        MacosMidi *const midi = (MacosMidi *)context;
        embed_u32 to = STREAM_OWN;
        // Explicit cast reads the number of the port back
        while ((port != EMBED_NULL) && (to < MIDI_STREAMS) &&
               (EMBED_ATOMIC_LOAD(&midi->joined[to]) != (embed_u32)(embed_word)port))
        {
            to += 1u;
        }
        const MIDIPacket *packet = &list->packet[0];
        for (UInt32 at = 0u; (to < MIDI_STREAMS) && (at < list->numPackets); at += 1u)
        {
            midi_stream_put(&midi->stream[to], packet->data, packet->length);
            packet = MIDIPacketNext(packet);
        }
    }
    (void)EMBED_ATOMIC_ADD_32(&s_midi.calls, 0xffffffffu);
}

// The endpoint `endpoint` into `port`, with its unique number as its id. macOS keeps that number for a port that comes
// back. The answer is 0 where the endpoint has no whole name
static int port_read(MIDIEndpointRef endpoint, int gives, MidiPort *port)
{
    *port = (MidiPort){.gives = gives ? 1u : 0u, .takes = gives ? 0u : 1u};
    SInt32 number = 0;
    CFStringRef name = EMBED_NULL;
    if ((endpoint == 0u) || (MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyUniqueID, &number) != noErr) ||
        (MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name) != noErr) || (name == EMBED_NULL))
    {
        return 0;
    }
    VerbaLinea id = mmgr_line_over(port->id, MIDI_PORT_BYTES);
    mmgr_line_decimal_signed(&id, number);
    (void)mmgr_line_finish(&id);
    const int whole = CFStringGetCString(name, port->name, MIDI_PORT_BYTES, kCFStringEncodingUTF8) != 0;
    CFRelease(name);
    return whole;
}

static ItemCount endpoints_counted(int gives)
{
    return gives ? MIDIGetNumberOfSources() : MIDIGetNumberOfDestinations();
}

static MIDIEndpointRef endpoint_at(ItemCount at, int gives)
{
    return gives ? MIDIGetSource(at) : MIDIGetDestination(at);
}

// the client of the program, made at the first call
static int client_made(CFStringRef name)
{
    return (s_midi.client != 0u) || (MIDIClientCreate(name, news_heard, EMBED_NULL, &s_midi.client) == noErr);
}

embed_u32 midi_device_listed(MidiPort *ports)
{
    embed_u32 count = 0u;
    for (int gives = 1; gives >= 0; gives -= 1)
    {
        const ItemCount most = endpoints_counted(gives);
        for (ItemCount at = 0u; (at < most) && (count < MIDI_PORTS); at += 1u)
        {
            count += port_read(endpoint_at(at, gives), gives, &ports[count]) ? 1u : 0u;
        }
    }
    return count;
}

// the name of the program, the last part of its path, or EMBED_NULL. The caller releases it
static CFStringRef program_named(void)
{
    char path[PLATFORM_PATH_BYTES];
    if (platform_program_path(path, EMBED_SIZEOF(path)) == 0u)
    {
        return EMBED_NULL;
    }
    const CFStringRef whole = CFStringCreateWithCString(EMBED_NULL, path, kCFStringEncodingUTF8);
    if (whole == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const CFRange slash = CFStringFind(whole, CFSTR("/"), kCFCompareBackwards);
    const CFIndex first = (slash.location == kCFNotFound) ? 0 : (slash.location + 1);
    const CFStringRef name =
        CFStringCreateWithSubstring(EMBED_NULL, whole, CFRangeMake(first, CFStringGetLength(whole) - first));
    CFRelease(whole);
    return name;
}

int midi_device_opened(MidiDevice *device)
{
    *device = (MidiDevice){0};
    const embed_u32 place = device_place(EMBED_NULL);
    const CFStringRef name = program_named();
    MacosMidi *const midi = ((name != EMBED_NULL) && (place != MACOS_DEVICES) && client_made(name))
                                ? g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(MacosMidi), g_game_owner)
                                : EMBED_NULL;
    int whole = midi != EMBED_NULL;
    if (whole)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = midi, .val = 0, .bytes = EMBED_SIZEOF(*midi));
        device->system = midi;
        device->open = 1u;
        midi->places = 1u;
        midi->seen = EMBED_ATOMIC_LOAD(&s_midi.news);
        whole = midi_stream_joined(&midi->stream[STREAM_OWN], midi->places);
        // Explicit cast gives the table the address of the record as a word
        EMBED_ATOMIC_STORE(&s_midi.device[place], (embed_word)midi);
        whole = whole && (MIDIInputPortCreate(s_midi.client, name, packets_heard, midi, &midi->in) == noErr) &&
                (MIDIOutputPortCreate(s_midi.client, name, &midi->out) == noErr) &&
                (MIDISourceCreate(s_midi.client, name, &midi->gives) == noErr) &&
                (MIDIDestinationCreate(s_midi.client, name, packets_heard, midi, &midi->takes) == noErr);
        MidiPort own;
        MidiPort hears;
        whole = whole && port_read(midi->gives, 1, &own) && port_read(midi->takes, 0, &hears) &&
                EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = device->own, .src = own.id, .cap = MIDI_PORT_BYTES) &&
                EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = device->hears, .src = hears.id, .cap = MIDI_PORT_BYTES);
    }
    if (name != EMBED_NULL)
    {
        CFRelease(name);
    }
    if (!whole)
    {
        midi_device_closed(device);
    }
    return whole;
}

// the place of the source `endpoint` among the streams of `midi`, or MIDI_STREAMS
static embed_u32 source_place(const MacosMidi *midi, MIDIEndpointRef endpoint)
{
    embed_u32 at = STREAM_OWN + 1u;
    while ((at < MIDI_STREAMS) && (midi->source[at] != endpoint))
    {
        at += 1u;
    }
    return at;
}

// the stream `at` without its port
static void stream_ended(MacosMidi *midi, embed_u32 at)
{
    midi->source[at] = 0u;
    EMBED_ATOMIC_STORE(&midi->joined[at], 0u);
    calls_ended();
    midi_stream_left(&midi->stream[at]);
}

// The source `endpoint` joined to a stream that is free. The answer is 0 where there is none, or where the system
// refuses it
static int source_joined(MacosMidi *midi, MIDIEndpointRef endpoint)
{
    embed_u32 at = STREAM_OWN + 1u;
    while ((at < MIDI_STREAMS) &&
           ((midi->source[at] != 0u) || (EMBED_ATOMIC_LOAD(&midi->stream[at].state) != MIDI_STREAM_FREE)))
    {
        at += 1u;
    }
    if (at == MIDI_STREAMS)
    {
        return 0;
    }
    midi->places += 1u;
    if (!midi_stream_joined(&midi->stream[at], midi->places))
    {
        return 0;
    }
    midi->source[at] = endpoint;
    EMBED_ATOMIC_STORE(&midi->joined[at], midi->places);
    // Explicit casts give the system the number of the port as the address that it hands back
    if (MIDIPortConnectSource(midi->in, endpoint, (void *)(embed_word)midi->places) != noErr)
    {
        stream_ended(midi, at);
        return 0;
    }
    return 1;
}

// The first source that `id` names, or each of them where `id` is empty or `every` is not 0. One that joined before
// stays as it is, and it counts for the answer
static int sources_joined(MidiDevice *device, const char *id, int every)
{
    MacosMidi *const midi = (MacosMidi *)device->system;
    const int each = id[0] == '\0';
    const ItemCount most = MIDIGetNumberOfSources();
    int joined = 0;
    for (ItemCount at = 0u; (each || every || !joined) && (at < most); at += 1u)
    {
        MidiPort port;
        const MIDIEndpointRef endpoint = MIDIGetSource(at);
        if ((endpoint != midi->gives) && port_read(endpoint, 1, &port) &&
            (each || text_same(port.id, id) || text_same(port.name, id)))
        {
            joined = (source_place(midi, endpoint) != MIDI_STREAMS) || source_joined(midi, endpoint) || joined;
        }
    }
    return joined;
}

int midi_device_joined(MidiDevice *device, const char *id, int gives)
{
    MacosMidi *const midi = (MacosMidi *)device->system;
    if (device->open == 0u)
    {
        return 0;
    }
    if (gives)
    {
        return sources_joined(device, id, 0);
    }
    const int each = id[0] == '\0';
    const ItemCount most = MIDIGetNumberOfDestinations();
    int joined = 0;
    for (ItemCount at = 0u; (each || !joined) && (at < most) && (midi->outputs < MIDI_STREAMS); at += 1u)
    {
        MidiPort port;
        const MIDIEndpointRef endpoint = MIDIGetDestination(at);
        if ((endpoint != midi->takes) && port_read(endpoint, 0, &port) &&
            (each || text_same(port.id, id) || text_same(port.name, id)))
        {
            midi->output[midi->outputs] = endpoint;
            midi->outputs += 1u;
            joined = 1;
        }
    }
    return joined;
}

int midi_device_followed(MidiDevice *device, const char *id)
{
    if (device->open == 0u)
    {
        return 0;
    }
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = device->wanted, .src = id, .cap = MIDI_PORT_BYTES);
    device->follows = 1u;
    return sources_joined(device, device->wanted, 1);
}

// whether the source `endpoint` is in the list of the system
static int source_there(MIDIEndpointRef endpoint)
{
    const ItemCount most = MIDIGetNumberOfSources();
    ItemCount at = 0u;
    while ((at < most) && (MIDIGetSource(at) != endpoint))
    {
        at += 1u;
    }
    return at < most;
}

void midi_device_watched(MidiDevice *device)
{
    MacosMidi *const midi = (MacosMidi *)device->system;
    if (device->open == 0u)
    {
        return;
    }
    // each of the news that waits, with no wait for more
    while (CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.0, 1) == kCFRunLoopRunHandledSource)
    {
    }
    const embed_u64 now = platform_clock_ns();
    const embed_u32 news = EMBED_ATOMIC_LOAD(&s_midi.news);
    if ((news == midi->seen) && ((now - midi->looked) < LOOK_NS))
    {
        return;
    }
    midi->seen = news;
    midi->looked = now;
    for (embed_u32 at = STREAM_OWN + 1u; at < MIDI_STREAMS; at += 1u)
    {
        if ((midi->source[at] != 0u) && !source_there(midi->source[at]))
        {
            (void)MIDIPortDisconnectSource(midi->in, midi->source[at]);
            stream_ended(midi, at);
        }
    }
    if (device->follows != 0u)
    {
        (void)sources_joined(device, device->wanted, 1);
    }
}

int midi_device_taken(MidiDevice *device, MidiMessage *message)
{
    return (device->open != 0u) &&
           midi_stream_taken(device, ((MacosMidi *)device->system)->stream, MIDI_STREAMS, message);
}

int midi_device_given(MidiDevice *device, const MidiMessage *message)
{
    MacosMidi *const midi = (MacosMidi *)device->system;
    if ((device->open == 0u) || (message->status < 0x80u) || (message->length >= MIDI_EXCLUSIVE_BYTES))
    {
        return 0;
    }
    embed_u32 count = ((message->status & 0xe0u) == 0xc0u) ? 2u : 3u;
    count = (message->status >= 0xf8u) ? 1u : count;
    midi->sent[0] = message->status;
    midi->sent[1] = message->first;
    midi->sent[2] = message->second;
    if (message->status == MIDI_EXCLUSIVE)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = midi->sent + 1, .src = message->bytes, .bytes = message->length);
        count = message->length + 1u;
    }
    // Explicit cast reads the cell as the list that CoreMIDI fills
    MIDIPacketList *const list = (MIDIPacketList *)(void *)midi->packets;
    // the packets of a source have the time of now, as a time of 0 is no time there
    if (MIDIPacketListAdd(list, EMBED_SIZEOF(midi->packets), MIDIPacketListInit(list), mach_absolute_time(), count,
                          midi->sent) == EMBED_NULL)
    {
        return 0;
    }
    int whole = MIDIReceived(midi->gives, list) == noErr;
    for (embed_u32 at = 0u; at < midi->outputs; at += 1u)
    {
        whole = (MIDISend(midi->out, midi->output[at], list) == noErr) && whole;
    }
    return whole;
}

void midi_device_closed(MidiDevice *device)
{
    MacosMidi *const midi = (MacosMidi *)device->system;
    if (device->open == 0u)
    {
        return;
    }
    // an open that failed leaves a 0 here, and the system refuses it
    (void)MIDIPortDispose(midi->in);
    (void)MIDIPortDispose(midi->out);
    (void)MIDIEndpointDispose(midi->gives);
    (void)MIDIEndpointDispose(midi->takes);
    const embed_u32 place = device_place(midi);
    if (place != MACOS_DEVICES)
    {
        EMBED_ATOMIC_STORE(&s_midi.device[place], 0u);
    }
    calls_ended();
    g_platform_guard->buf_release(midi, g_game_owner);
    device->system = EMBED_NULL;
    device->open = 0u;
}
#endif

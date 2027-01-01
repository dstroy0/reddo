// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// windows_midi.c: the MIDI ports of Windows (midi_device.h), which are those of WinMM. The ports that give messages and
// those that take them are two lists, and a keyboard with both ways is in each of them.
//
// A thread of the system calls the program with the bytes of a port. No call of WinMM can come from inside that call.
// Thus the call puts the bytes into the stream of the port (midi_stream.h), and midi_device_watched gives the buffers
// back to the system. Windows gives no news of a port that comes or goes without a window. midi_device_watched reads
// the list of the ports for it
#if defined(_WIN32)
#include <windows.h>
// windows.h comes first, as mmsystem.h takes its types
#include <mmsystem.h>

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "midi_stream.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "platform/windows/platform_windows.h"

// the buffers of a port for its exclusive messages, and their bytes
#define INPUT_BUFFERS 4u
#define INPUT_BYTES 1024u
// the time between two looks at the list of the ports
#define LOOK_NS 500000000ULL
// The time for an exclusive message to go out, after which the port gives it back. The longest one takes 1.4 s on a
// cable
#define SEND_NS 5000000000ULL
// the first status of the system, and the first one that has no other byte
#define STATUS_SYSTEM 0xf0u
#define STATUS_TIME 0xf8u
// a status with no effect, which ends an exclusive message that is not whole
#define STATUS_TUNE 0xf6u

// A port that gives messages, whose stream has the same place. `spent` is 1 for a buffer that the system filled
typedef struct
{
    HMIDIIN handle;
    embed_u32 open;
    char name[MIDI_PORT_BYTES];
    MIDIHDR header[INPUT_BUFFERS];
    embed_atomic_u32 spent[INPUT_BUFFERS];
    embed_u8 bytes[INPUT_BUFFERS][INPUT_BYTES];
} WindowsInput;

// The record of a device. `places` counts the ports that joined, and `looked` is the clock at the last look at the
// list. `sent` has the bytes of an exclusive message while it goes out
typedef struct
{
    MidiStream stream[MIDI_STREAMS];
    WindowsInput input[MIDI_STREAMS];
    HMIDIOUT output[MIDI_STREAMS];
    embed_u32 outputs;
    embed_u32 places;
    embed_u64 looked;
    embed_u8 sent[MIDI_EXCLUSIVE_BYTES];
} WindowsMidi;

static int text_same(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = MIDI_PORT_BYTES) != 0;
}

// The port `at` of the list that gives messages, or of the other one, into `port`. Its id has the number of the list
// and its own. The answer is 0 where the port went away or has no whole name
static int port_read(UINT at, int gives, MidiPort *port)
{
    MIDIINCAPSW in = {0};
    MIDIOUTCAPSW out = {0};
    *port = (MidiPort){.gives = gives ? 1u : 0u, .takes = gives ? 0u : 1u};
    const MMRESULT read = gives ? midiInGetDevCapsW(at, &in, (UINT)EMBED_SIZEOF(in))
                                : midiOutGetDevCapsW(at, &out, (UINT)EMBED_SIZEOF(out));
    VerbaLinea id = mmgr_line_over(port->id, MIDI_PORT_BYTES);
    mmgr_line_decimal(&id, port->takes, 1u);
    mmgr_line_ch(&id, ':');
    mmgr_line_decimal(&id, at, 1u);
    (void)mmgr_line_finish(&id);
    return (read == MMSYSERR_NOERROR) && platform_narrow(gives ? in.szPname : out.szPname, port->name, MIDI_PORT_BYTES);
}

static UINT ports_counted(int gives)
{
    return gives ? midiInGetNumDevs() : midiOutGetNumDevs();
}

embed_u32 midi_device_listed(MidiPort *ports)
{
    embed_u32 count = 0u;
    for (int gives = 1; gives >= 0; gives -= 1)
    {
        const UINT most = ports_counted(gives);
        for (UINT at = 0u; (at < most) && (count < MIDI_PORTS); at += 1u)
        {
            count += port_read(at, gives, &ports[count]) ? 1u : 0u;
        }
    }
    return count;
}

// the call of the system with the bytes of a port
static void CALLBACK input_heard(HMIDIIN handle, UINT news, DWORD_PTR context, DWORD_PTR first, DWORD_PTR second)
{
    (void)handle;
    (void)second;
    // Explicit cast reads the context as the stream that the open gave
    MidiStream *const stream = (MidiStream *)context;
    if (news == MIM_DATA)
    {
        // the status is the lowest byte, and the bytes of the message come after it. WinMM writes each status out
        const embed_u8 bytes[3] = {(embed_u8)first, (embed_u8)(first >> 8u), (embed_u8)(first >> 16u)};
        const embed_u32 two = ((bytes[0] & 0xe0u) == 0xc0u) ? 2u : 3u;
        if ((bytes[0] < STATUS_SYSTEM) || (bytes[0] >= STATUS_TIME))
        {
            midi_stream_put(stream, bytes, (bytes[0] >= STATUS_TIME) ? 1u : two);
        }
    }
    if ((news == MIM_LONGDATA) || (news == MIM_LONGERROR))
    {
        // Explicit casts read the word as the header that came back, and its own word as the mark of its buffer
        const MIDIHDR *const header = (const MIDIHDR *)first;
        static const embed_u8 s_ends = STATUS_TUNE;
        midi_stream_put(stream, (const embed_u8 *)header->lpData, header->dwBytesRecorded);
        midi_stream_put(stream, &s_ends, (news == MIM_LONGERROR) ? 1u : 0u);
        EMBED_ATOMIC_STORE((embed_atomic_u32 *)header->dwUser, 1u);
    }
}

// the buffer `at` of `input` to the system, which fills it with the next exclusive message
static void buffer_given(WindowsInput *input, embed_u32 at)
{
    EMBED_ATOMIC_STORE(&input->spent[at], 0u);
    input->header[at].dwBytesRecorded = 0u;
    (void)midiInAddBuffer(input->handle, &input->header[at], (UINT)EMBED_SIZEOF(MIDIHDR));
}

static void input_closed(WindowsMidi *midi, embed_u32 at)
{
    WindowsInput *const input = &midi->input[at];
    // the reset gives each buffer back, and a port closes only after that
    (void)midiInReset(input->handle);
    for (embed_u32 each = 0u; each < INPUT_BUFFERS; each += 1u)
    {
        (void)midiInUnprepareHeader(input->handle, &input->header[each], (UINT)EMBED_SIZEOF(MIDIHDR));
    }
    (void)midiInClose(input->handle);
    input->open = 0u;
    midi_stream_left(&midi->stream[at]);
}

// The port `port`, the one at `index` of its list, open on a free stream. The answer is 0 where no stream is free or
// the system refuses it, as for a port that another program has
static int input_opened(WindowsMidi *midi, UINT index, const MidiPort *port)
{
    embed_u32 at = 0u;
    while ((at < MIDI_STREAMS) && (EMBED_ATOMIC_LOAD(&midi->stream[at].state) != MIDI_STREAM_FREE))
    {
        at += 1u;
    }
    if (at == MIDI_STREAMS)
    {
        return 0;
    }
    WindowsInput *const input = &midi->input[at];
    MidiStream *const stream = &midi->stream[at];
    // Explicit casts give WinMM the call and its context as the words that it takes
    if (midiInOpen(&input->handle, index, (DWORD_PTR)input_heard, (DWORD_PTR)stream, CALLBACK_FUNCTION) !=
        MMSYSERR_NOERROR)
    {
        return 0;
    }
    midi->places += 1u;
    int whole = midi_stream_joined(stream, midi->places);
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = input->name, .src = port->name, .cap = MIDI_PORT_BYTES);
    input->open = 1u;
    for (embed_u32 each = 0u; each < INPUT_BUFFERS; each += 1u)
    {
        // Explicit casts give the header its bytes as text, and the address of its mark as its own word
        input->header[each] = (MIDIHDR){.lpData = (LPSTR)input->bytes[each],
                                        .dwBufferLength = INPUT_BYTES,
                                        .dwUser = (DWORD_PTR)&input->spent[each]};
        whole = whole && (midiInPrepareHeader(input->handle, &input->header[each], (UINT)EMBED_SIZEOF(MIDIHDR)) ==
                          MMSYSERR_NOERROR);
        if (whole)
        {
            buffer_given(input, each);
        }
    }
    whole = whole && (midiInStart(input->handle) == MMSYSERR_NOERROR);
    if (!whole)
    {
        input_closed(midi, at);
    }
    return whole;
}

// the count of the open ports whose name is `name`
static embed_u32 inputs_named(const WindowsMidi *midi, const char *name)
{
    embed_u32 count = 0u;
    for (embed_u32 at = 0u; at < MIDI_STREAMS; at += 1u)
    {
        count += ((midi->input[at].open != 0u) && text_same(midi->input[at].name, name)) ? 1u : 0u;
    }
    return count;
}

// the count of the ports of the list that give messages and have the name `name`
static embed_u32 inputs_listed(const char *name)
{
    embed_u32 count = 0u;
    const UINT most = midiInGetNumDevs();
    for (UINT at = 0u; at < most; at += 1u)
    {
        MidiPort port;
        count += (port_read(at, 1, &port) && text_same(port.name, name)) ? 1u : 0u;
    }
    return count;
}

// Each port of the list that gives messages, that `id` names and that is not open yet, or the first one for a name. The
// number of a port changes where another one goes away. Thus the count of the open ports of a name tells whether one of
// them is new. The system refuses a second open of the same port
static int inputs_joined(MidiDevice *device, const char *id)
{
    WindowsMidi *const midi = (WindowsMidi *)device->system;
    const int each = id[0] == '\0';
    const UINT most = midiInGetNumDevs();
    int joined = 0;
    for (UINT at = 0u; (each || !joined) && (at < most); at += 1u)
    {
        MidiPort port;
        if (!port_read(at, 1, &port) || (!each && !text_same(port.id, id) && !text_same(port.name, id)))
        {
            continue;
        }
        const embed_u32 open = inputs_named(midi, port.name);
        const int there = each ? (open >= inputs_listed(port.name)) : (open != 0u);
        joined = there || input_opened(midi, at, &port) || joined;
    }
    return joined;
}

int midi_device_opened(MidiDevice *device)
{
    *device = (MidiDevice){.system = g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(WindowsMidi), g_game_owner)};
    if (device->system == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = device->system, .val = 0, .bytes = EMBED_SIZEOF(WindowsMidi));
    device->open = 1u;
    return 1;
}

int midi_device_joined(MidiDevice *device, const char *id, int gives)
{
    WindowsMidi *const midi = (WindowsMidi *)device->system;
    if (device->open == 0u)
    {
        return 0;
    }
    if (gives)
    {
        return inputs_joined(device, id);
    }
    const int each = id[0] == '\0';
    const UINT most = midiOutGetNumDevs();
    int joined = 0;
    for (UINT at = 0u; (each || !joined) && (at < most) && (midi->outputs < MIDI_STREAMS); at += 1u)
    {
        MidiPort port;
        if (port_read(at, 0, &port) && (each || text_same(port.id, id) || text_same(port.name, id)) &&
            (midiOutOpen(&midi->output[midi->outputs], at, 0u, 0u, CALLBACK_NULL) == MMSYSERR_NOERROR))
        {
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
    // an id is a place in the list, and another port can have it later. The name stays
    const UINT most = midiInGetNumDevs();
    for (UINT at = 0u; at < most; at += 1u)
    {
        MidiPort port;
        if (port_read(at, 1, &port) && text_same(port.id, id))
        {
            (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = device->wanted, .src = port.name,
                             .cap = MIDI_PORT_BYTES);
        }
    }
    device->follows = 1u;
    return inputs_joined(device, device->wanted);
}

void midi_device_watched(MidiDevice *device)
{
    WindowsMidi *const midi = (WindowsMidi *)device->system;
    if (device->open == 0u)
    {
        return;
    }
    for (embed_u32 at = 0u; at < (MIDI_STREAMS * INPUT_BUFFERS); at += 1u)
    {
        WindowsInput *const input = &midi->input[at / INPUT_BUFFERS];
        if ((input->open != 0u) && (EMBED_ATOMIC_LOAD(&input->spent[at % INPUT_BUFFERS]) != 0u))
        {
            buffer_given(input, at % INPUT_BUFFERS);
        }
    }
    const embed_u64 now = platform_clock_ns();
    if ((now - midi->looked) < LOOK_NS)
    {
        return;
    }
    midi->looked = now;
    for (embed_u32 at = 0u; at < MIDI_STREAMS; at += 1u)
    {
        // Two ports can have one name, and the list does not say which of them went. Both close then, and the one that
        // is still there joins again
        WindowsInput *const input = &midi->input[at];
        if ((input->open != 0u) && (inputs_named(midi, input->name) > inputs_listed(input->name)))
        {
            char name[MIDI_PORT_BYTES];
            (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = input->name, .cap = MIDI_PORT_BYTES);
            for (embed_u32 each = at; each < MIDI_STREAMS; each += 1u)
            {
                if ((midi->input[each].open != 0u) && text_same(midi->input[each].name, name))
                {
                    input_closed(midi, each);
                }
            }
        }
    }
    if (device->follows != 0u)
    {
        (void)inputs_joined(device, device->wanted);
    }
}

int midi_device_taken(MidiDevice *device, MidiMessage *message)
{
    return (device->open != 0u) &&
           midi_stream_taken(device, ((WindowsMidi *)device->system)->stream, MIDI_STREAMS, message);
}

// The `count` bytes of `midi->sent` to `output`, with a wait for their end. The bytes belong to the driver up to then,
// and it refuses to let the header go before that
static int exclusive_sent(WindowsMidi *midi, HMIDIOUT output, embed_u32 count)
{
    MIDIHDR header = {.lpData = (LPSTR)midi->sent, .dwBufferLength = count, .dwBytesRecorded = count};
    const UINT size = (UINT)EMBED_SIZEOF(header);
    if (midiOutPrepareHeader(output, &header, size) != MMSYSERR_NOERROR)
    {
        return 0;
    }
    int whole = midiOutLongMsg(output, &header, size) == MMSYSERR_NOERROR;
    const embed_u64 begun = platform_clock_ns();
    while (midiOutUnprepareHeader(output, &header, size) == MIDIERR_STILLPLAYING)
    {
        if (whole && ((platform_clock_ns() - begun) > SEND_NS))
        {
            // the reset gives the header back
            whole = 0;
            (void)midiOutReset(output);
        }
        platform_paused(1u);
    }
    return whole;
}

int midi_device_given(MidiDevice *device, const MidiMessage *message)
{
    WindowsMidi *const midi = (WindowsMidi *)device->system;
    if ((device->open == 0u) || (message->status < 0x80u) || (message->length >= MIDI_EXCLUSIVE_BYTES))
    {
        return 0;
    }
    const int exclusive = message->status == MIDI_EXCLUSIVE;
    if (exclusive)
    {
        midi->sent[0] = MIDI_EXCLUSIVE;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = midi->sent + 1, .src = message->bytes, .bytes = message->length);
    }
    const DWORD word = (DWORD)message->status | ((DWORD)message->first << 8u) | ((DWORD)message->second << 16u);
    int whole = 1;
    for (embed_u32 at = 0u; at < midi->outputs; at += 1u)
    {
        whole = (exclusive ? exclusive_sent(midi, midi->output[at], message->length + 1u)
                           : (midiOutShortMsg(midi->output[at], word) == MMSYSERR_NOERROR)) &&
                whole;
    }
    return whole;
}

void midi_device_closed(MidiDevice *device)
{
    WindowsMidi *const midi = (WindowsMidi *)device->system;
    if (device->open == 0u)
    {
        return;
    }
    for (embed_u32 at = 0u; at < MIDI_STREAMS; at += 1u)
    {
        if (midi->input[at].open != 0u)
        {
            input_closed(midi, at);
        }
    }
    for (embed_u32 at = 0u; at < midi->outputs; at += 1u)
    {
        (void)midiOutClose(midi->output[at]);
    }
    g_platform_guard->buf_release(midi, g_game_owner);
    device->system = EMBED_NULL;
    device->open = 0u;
}
#endif

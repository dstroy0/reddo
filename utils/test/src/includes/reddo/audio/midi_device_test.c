// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_device_test.c: the check of the MIDI ports. Two devices of the check join each other through the system. Each
// message that the one gives arrives at the other one as it was. A port that comes later joins by itself, and one that
// goes away leaves no key down. A system with no MIDI opens no device and lists
// no port. A program of Windows has no port of its own, and the check of it there is that of a device with no port
#include "../../../../../../includes/reddo/audio/midi_device.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// The turns of 10 ms after which a port that came is there. Linux says it with the messages themselves, and macOS says
// it at its own time. Then the count of the times that a loose plug comes and goes
#if !defined(SETTLE_TURNS) && defined(__linux__)
#define SETTLE_TURNS 0u
#define LOOSE_TURNS 40u
#elif !defined(SETTLE_TURNS)
#define SETTLE_TURNS 60u
#define LOOSE_TURNS 4u
#endif

static MidiDevice s_from;
static MidiDevice s_to;
static MidiPort s_ports[MIDI_PORTS];

// the message that arrives at s_to in a second
static int arrived(MidiMessage *message)
{
    for (int at = 0; at < 1000; at += 1)
    {
        midi_device_watched(&s_to);
        if (midi_device_taken(&s_to, message))
        {
            return 1;
        }
        platform_paused(1u);
    }
    return 0;
}

// the id of the port of `device` in the list, or EMBED_NULL
static const char *port_of(const MidiDevice *device, embed_u32 count)
{
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = device->own, .other = s_ports[at].id, .cap = MIDI_PORT_BYTES))
        {
            return (s_ports[at].gives && (s_ports[at].name[0] != '\0')) ? s_ports[at].id : EMBED_NULL;
        }
    }
    return EMBED_NULL;
}

static void messages_checked(void)
{
    static const embed_u8 s_sent[][3] = {{0x90u, 60u, 100u}, {0x85u, 1u, 64u},  {0xafu, 127u, 3u}, {0xb2u, 7u, 99u},
                                         {0xc9u, 48u, 0u},   {0xd1u, 77u, 0u},  {0xe3u, 0u, 0u},   {0xe3u, 127u, 127u},
                                         {0xe3u, 0u, 64u},   {0xe4u, 113u, 21u}};
    MidiMessage message = {0};
    int right = 1;
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(s_sent) / 3u); at += 1u)
    {
        const MidiMessage sent = {.status = s_sent[at][0], .first = s_sent[at][1], .second = s_sent[at][2]};
        right = right && midi_device_given(&s_from, &sent);
    }
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(s_sent) / 3u); at += 1u)
    {
        right = right && arrived(&message) && (message.status == s_sent[at][0]) && (message.first == s_sent[at][1]) &&
                (message.second == s_sent[at][2]);
    }
    check_that(right, "each message of a channel arrives as it was, in its order");
}

static void exclusive_checked(void)
{
    static embed_u8 s_bytes[MIDI_EXCLUSIVE_BYTES];
    MidiMessage message = {0};
    int right = 1;
    for (embed_u32 length = 2u; right && (length < MIDI_EXCLUSIVE_BYTES); length = (length * 3u) + 1u)
    {
        for (embed_u32 at = 0u; at < (length - 1u); at += 1u)
        {
            s_bytes[at] = (embed_u8)((at * 7u) & 0x7fu);
        }
        s_bytes[length - 1u] = 0xf7u;
        const MidiMessage sent = {.status = 0xf0u, .bytes = s_bytes, .length = length};
        const MidiMessage after = {.status = 0x90u, .first = 61u, .second = 1u};
        right = midi_device_given(&s_from, &sent) && midi_device_given(&s_from, &after) && arrived(&message) &&
                (message.status == 0xf0u) && (message.length == length) &&
                (EMBED_CALL(memor.cmp, MemoriaCfg, .src = message.bytes, .other = s_bytes, .bytes = length) == 0) &&
                arrived(&message) && (message.status == 0x90u) && (message.first == 61u);
    }
    check_that(right, "an exclusive message of each length arrives whole, and so does the message after it");
    const MidiMessage longer = {.status = 0xf0u, .bytes = s_bytes, .length = MIDI_EXCLUSIVE_BYTES};
    check_that(!midi_device_given(&s_from, &longer) && !midi_device_taken(&s_to, &message),
               "an exclusive message that is too long is a refusal");
}

static MidiDevice s_other;

static int given(MidiDevice *device, embed_u32 status, embed_u32 first, embed_u32 second)
{
    const MidiMessage message = {.status = (embed_u8)status, .first = (embed_u8)first, .second = (embed_u8)second};
    return midi_device_given(device, &message);
}

// whether the next message at s_to is this one
static int comes(embed_u32 status, embed_u32 first)
{
    MidiMessage message = {0};
    return arrived(&message) && (message.status == status) && (message.first == first);
}

static int none_comes(void)
{
    MidiMessage message = {0};
    return !midi_device_taken(&s_to, &message);
}

// the time for the ports that came to join s_to, in which no message arrives
static int settled(void)
{
    int right = none_comes();
    for (embed_u32 at = 0u; at < SETTLE_TURNS; at += 1u)
    {
        platform_paused(10u);
        midi_device_watched(&s_to);
        right = none_comes() && right;
    }
    return right;
}

// s_to follows the port `wanted`, which is not there yet. A device that opens then gives its messages. It goes away and
// comes back many times, as with a plug that is loose, and another keyboard holds its keys all the time
static int comes_later(const char *wanted)
{
    int right = midi_device_opened(&s_to);
    // with no name, each port of the system joins, and a system can have some
    right = right && (!midi_device_followed(&s_to, wanted) || (wanted[0] == '\0'));
    right = right && midi_device_opened(&s_other) && settled() && given(&s_other, 0x93u, 60u, 9u) &&
            given(&s_other, 0xb3u, 64u, 127u) && comes(0x93u, 60u) && comes(0xb3u, 64u);
    for (embed_u32 at = 0u; right && (at < LOOSE_TURNS); at += 1u)
    {
        const embed_u32 key = (at * 29u) & 127u;
        right = midi_device_opened(&s_from) && settled() && given(&s_from, 0x93u, key, 100u) &&
                given(&s_from, 0x95u, 5u, 100u) && given(&s_from, 0x95u, 5u, 0u) && given(&s_from, 0xe5u, 0u, 99u) &&
                comes(0x93u, key) && comes(0x95u, 5u) && comes(0x95u, 5u) && comes(0xe5u, 0u);
        midi_device_closed(&s_from);
        // its one key that is down goes up, and its bend goes back. The other keyboard keeps its key and its pedal
        right = right && comes(0x83u, key) && comes(0xb5u, 121u) && none_comes();
    }
    midi_device_closed(&s_other);
    right = right && comes(0x83u, 60u) && comes(0xb3u, 121u) && none_comes();
    midi_device_closed(&s_to);
    return right;
}

// A port that sends the status fe and then goes silent loses its keys, as after a cable that came out behind it. One
// with no such status can be silent for as long as it wants
static int goes_silent(const char *name)
{
    int right = midi_device_opened(&s_to) && !midi_device_followed(&s_to, name) && midi_device_opened(&s_other) &&
                midi_device_opened(&s_from) && settled() && given(&s_other, 0x90u, 50u, 9u) && comes(0x90u, 50u) &&
                given(&s_from, 0x90u, 70u, 9u) && comes(0x90u, 70u);
    for (embed_u32 at = 0u; right && (at < 7u); at += 1u)
    {
        right = given(&s_from, 0xfeu, 0u, 0u) && none_comes();
        platform_paused(100u);
    }
    right = right && none_comes();
    platform_paused(400u);
    right = right && comes(0x80u, 70u) && none_comes();
    // the port is still there, and its next message is as before
    right = right && given(&s_from, 0x90u, 71u, 9u) && comes(0x90u, 71u) && none_comes();
    midi_device_closed(&s_from);
    right = right && comes(0x80u, 71u) && none_comes();
    midi_device_closed(&s_other);
    midi_device_closed(&s_to);
    return right;
}

// more messages than the system keeps for a program, with the end of a note among them
static int floods(const char *name)
{
    int right = midi_device_opened(&s_to) && !midi_device_followed(&s_to, name) && midi_device_opened(&s_from) &&
                settled() && given(&s_from, 0x90u, 40u, 9u) && comes(0x90u, 40u);
    for (embed_u32 at = 0u; at < 5000u; at += 1u)
    {
        // the system refuses some of them
        (void)given(&s_from, 0xb0u, 7u, at & 127u);
    }
    (void)given(&s_from, 0x80u, 40u, 0u);
    MidiMessage message = {0};
    embed_u32 ups = 0u;
    while (right && arrived(&message))
    {
        ups += ((message.status == 0x80u) && (message.first == 40u)) ? 1u : 0u;
    }
    // the key goes up at the loss, and its own end can arrive after that
    right = right && (ups != 0u) && given(&s_from, 0x90u, 41u, 9u) && comes(0x90u, 41u);
    midi_device_closed(&s_from);
    midi_device_closed(&s_to);
    return right;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    const int opened = midi_device_opened(&s_from) && midi_device_opened(&s_to);
    const embed_u32 count = midi_device_listed(s_ports);
    if (!opened)
    {
        MidiMessage message = {0};
        check_that((count == 0u) && !midi_device_taken(&s_from, &message) && !midi_device_given(&s_from, &message),
                   "a system with no MIDI opens no device and lists no port");
        return check_ended();
    }
    if (s_from.own[0] == '\0')
    {
        MidiMessage message = {0};
        int right = !midi_device_joined(&s_to, "no such port", 1) && !midi_device_joined(&s_to, "no such port", 0) &&
                    !midi_device_followed(&s_to, "no such port");
        for (embed_u32 at = 0u; at < 60u; at += 1u)
        {
            midi_device_watched(&s_to);
            right = right && !midi_device_taken(&s_to, &message);
            platform_paused(10u);
        }
        for (embed_u32 at = 0u; at < count; at += 1u)
        {
            right = right && (s_ports[at].id[0] != '\0') && (s_ports[at].name[0] != '\0') &&
                    (s_ports[at].gives != s_ports[at].takes);
        }
        midi_device_closed(&s_from);
        midi_device_closed(&s_to);
        check_that(right && (s_to.open == 0u),
                   "a port that is not there gives no message, and each listed one has a name");
        return check_ended();
    }
    const char *const id = port_of(&s_from, count);
    // each device of the check has the name of the program
    char name[MIDI_PORT_BYTES] = "";
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        if (s_ports[at].id == id)
        {
            (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = s_ports[at].name,
                             .cap = MIDI_PORT_BYTES);
        }
    }
    check_that((id != EMBED_NULL) && (port_of(&s_to, count) != EMBED_NULL), "the list has the port of each program");
    check_that((id != EMBED_NULL) && midi_device_joined(&s_to, id, 1) && !midi_device_joined(&s_to, "no such port", 1),
               "a port joins by its id, and one that is not there is a refusal");
    messages_checked();
    exclusive_checked();
    midi_device_closed(&s_from);
    midi_device_closed(&s_to);
    check_that((port_of(&s_from, midi_device_listed(s_ports)) == EMBED_NULL) && (s_from.open == 0u),
               "a device that closes is not in the list");
    check_that(comes_later(""), "a port that comes and goes joins each time, and it lifts its own keys alone");
    check_that((name[0] != '\0') && comes_later(name), "a port of one name joins as it comes");
    check_that(goes_silent(name), "a port whose sign of life stops lifts its own keys alone");
    check_that(floods(name), "a flood of messages leaves no key down");
    return check_ended();
}

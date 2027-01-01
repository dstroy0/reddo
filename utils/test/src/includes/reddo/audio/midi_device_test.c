// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_device_test.c: the check of the MIDI ports. Two devices of the check join each other through the system. Each
// message that the one gives arrives at the other one as it was. A system with no MIDI opens no device and lists
// no port
#include "../../../../../../includes/reddo/audio/midi_device.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

static MidiDevice s_from;
static MidiDevice s_to;
static MidiPort s_ports[MIDI_PORTS];

// the message that arrives at s_to in a tenth of a second
static int arrived(MidiMessage *message)
{
    for (int at = 0; at < 100; at += 1)
    {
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
    char id[MIDI_PORT_BYTES];
    VerbaLinea line = mmgr_line_over(id, EMBED_SIZEOF(id));
    mmgr_line_decimal(&line, device->client, 1u);
    mmgr_line_put(&line, ":0");
    (void)mmgr_line_finish(&line);
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = id, .other = s_ports[at].id, .cap = MIDI_PORT_BYTES))
        {
            return (s_ports[at].gives && s_ports[at].takes && (s_ports[at].name[0] != '\0')) ? s_ports[at].id
                                                                                             : EMBED_NULL;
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
    const char *const id = port_of(&s_from, count);
    check_that((id != EMBED_NULL) && (port_of(&s_to, count) != EMBED_NULL), "the list has the port of each program");
    check_that((id != EMBED_NULL) && midi_device_joined(&s_to, id, 1) && !midi_device_joined(&s_to, "no such port", 1),
               "a port joins by its id, and one that is not there is a refusal");
    messages_checked();
    exclusive_checked();
    midi_device_closed(&s_from);
    midi_device_closed(&s_to);
    check_that((port_of(&s_from, midi_device_listed(s_ports)) == EMBED_NULL) && (s_from.open == 0u),
               "a device that closes is not in the list");
    return check_ended();
}

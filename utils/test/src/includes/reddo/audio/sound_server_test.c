// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sound_server_test.c: the check of the client of a sound server (linux_sound_server.c), against a server of the check
// on a socket in its folder. The login, the stream and the frames have the bytes of the protocol. A stream on an output
// that the server does not have goes to the default one. The list has each output with a name.
//
// A server that says nothing of use, one that ends, and no server at all each give a refusal
#include "../../../check/check.h"
#include "platform/platform.h"

#if defined(__linux__)
#include "../../../../../../includes/reddo/audio/linux_sound_server.h"
#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/posix/posix_kernel.h"

#define TEXT_BYTES 4096u
#define CHANNEL 7u
#define BUFFER_FRAMES 2400u

// bytes under construction, or those of a packet
typedef struct
{
    embed_u8 bytes[TEXT_BYTES];
    embed_u32 count;
    embed_u32 channel;
} Packet;

// what the server of the check saw: each is 1 where the message was right
typedef struct
{
    int listener;
    int login;
    int name;
    int refused;
    int stream;
    int frames;
    int list;
} Seen;

static Seen s_seen;

static void put(Packet *packet, const void *bytes, embed_u32 count)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = packet->bytes + packet->count, .src = bytes, .bytes = count);
    packet->count += count;
}

static void put_byte(Packet *packet, embed_u8 value)
{
    put(packet, &value, 1u);
}

static void put_wide(Packet *packet, embed_u32 value)
{
    const embed_u8 bytes[4] = {(embed_u8)(value >> 24u), (embed_u8)(value >> 16u), (embed_u8)(value >> 8u),
                               (embed_u8)value};
    put(packet, bytes, 4u);
}

static void put_number(Packet *packet, embed_u32 value)
{
    put_byte(packet, 'L');
    put_wide(packet, value);
}

static void put_text(Packet *packet, const char *text)
{
    put_byte(packet, 't');
    put(packet, text, (embed_u32)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = TEXT_BYTES) + 1u);
}

static int take(int socket, void *out, embed_u32 count)
{
    embed_u32 done = 0u;
    while (done < count)
    {
        const kernel_ssize got = kernel_recv(socket, (embed_u8 *)out + done, count - done, 0);
        if (got <= 0)
        {
            return 0;
        }
        done += (embed_u32)got;
    }
    return 1;
}

static embed_u32 wide_at(const embed_u8 *bytes)
{
    return ((embed_u32)bytes[0] << 24u) | ((embed_u32)bytes[1] << 16u) | ((embed_u32)bytes[2] << 8u) | bytes[3];
}

static int packet_taken(int socket, Packet *packet)
{
    embed_u8 head[20];
    if (!take(socket, head, 20u))
    {
        return 0;
    }
    packet->count = wide_at(head);
    packet->channel = wide_at(head + 4);
    const embed_u32 rest = wide_at(head + 8) | wide_at(head + 12) | wide_at(head + 16);
    return (rest == 0u) && (packet->count <= TEXT_BYTES) && take(socket, packet->bytes, packet->count);
}

// the packet `packet` to the client, in two parts, as a socket can give them
static void packet_given(int socket, const Packet *packet)
{
    Packet head = {.count = 0u};
    put_wide(&head, packet->count);
    put_wide(&head, packet->channel);
    put_wide(&head, 0u);
    put_wide(&head, 0u);
    put_wide(&head, 0u);
    (void)kernel_send(socket, head.bytes, 7u, 0);
    platform_paused(2u);
    (void)kernel_send(socket, head.bytes + 7, 13u, 0);
    (void)kernel_send(socket, packet->bytes, packet->count, 0);
}

static Packet message_of(embed_u32 command, embed_u32 tag)
{
    Packet packet = {.count = 0u, .channel = 0xffffffffu};
    put_number(&packet, command);
    put_number(&packet, tag);
    return packet;
}

static int same(const Packet *packet, const Packet *other)
{
    return (packet->count == other->count) && (packet->channel == other->channel) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = packet->bytes, .other = other->bytes, .bytes = packet->count) ==
            0);
}

// the login and the name of a client, both answered
static int entered(int socket)
{
    static Packet s_packet;
    Packet login = message_of(8u, 8u);
    put_number(&login, 12u);
    put_byte(&login, 'x');
    put_wide(&login, 256u);
    const embed_u8 cookie[256] = {0u};
    put(&login, cookie, 256u);
    s_seen.login = packet_taken(socket, &s_packet) && same(&s_packet, &login);
    Packet reply = message_of(2u, 8u);
    put_number(&reply, 35u);
    packet_given(socket, &reply);
    // the name is that of the program, a text that ends the message
    s_seen.name = packet_taken(socket, &s_packet) && (wide_at(s_packet.bytes + 1) == 9u) &&
                  (s_packet.bytes[10] == 't') && (s_packet.count > 12u) && (s_packet.bytes[s_packet.count - 1u] == 0u);
    reply = message_of(2u, 9u);
    packet_given(socket, &reply);
    return s_seen.login && s_seen.name;
}

// the message of a new stream on the output `id`, past its name
static Packet stream_of(const char *id)
{
    Packet want = {.count = 0u, .channel = 0xffffffffu};
    const embed_u8 samples[] = {'a', 7u, 2u, 0u, 0u, 0xbbu, 0x80u, 'm', 2u, 1u, 2u};
    put(&want, samples, EMBED_SIZEOF(samples));
    put_number(&want, 0xffffffffu);
    if (id[0] != '\0')
    {
        put_text(&want, id);
    }
    else
    {
        put_byte(&want, 'N');
    }
    put_number(&want, 0xffffffffu);
    put_byte(&want, '0');
    put_number(&want, BUFFER_FRAMES * 8u);
    put_number(&want, 0xffffffffu);
    put_number(&want, BUFFER_FRAMES * 2u);
    put_number(&want, 0u);
    const embed_u8 levels[] = {'v', 2u, 0u, 1u, 0u, 0u, 0u, 1u, 0u, 0u, '0', '0', '0', '0', '0', '0', '0'};
    put(&want, levels, EMBED_SIZEOF(levels));
    return want;
}

// a message of a new stream taken from the client, against the one for the output `id`
static int stream_taken(int socket, const char *id)
{
    static Packet s_packet;
    const Packet want = stream_of(id);
    if (!packet_taken(socket, &s_packet) || (wide_at(s_packet.bytes + 1) != 3u) || (s_packet.bytes[10] != 't') ||
        (s_packet.count < want.count))
    {
        return 0;
    }
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_packet.bytes + (s_packet.count - want.count), .other = want.bytes,
                      .bytes = want.count) == 0;
}

// The first client: a stream on an output that is not there, then one on the default output. It gets requests, and it
// gives frames. The stream then ends
static void stream_served(int socket)
{
    static Packet s_packet;
    if (!entered(socket))
    {
        return;
    }
    s_seen.refused = stream_taken(socket, "gone");
    Packet reply = message_of(0u, 3u);
    put_number(&reply, 5u);
    packet_given(socket, &reply);
    s_seen.stream = stream_taken(socket, "");
    // an event before the answer is none of it
    reply = message_of(66u, 0xffffffffu);
    put_number(&reply, 1u);
    packet_given(socket, &reply);
    reply = message_of(2u, 3u);
    put_number(&reply, CHANNEL);
    put_number(&reply, 40u);
    put_number(&reply, 800u);
    put_number(&reply, 9600u);
    packet_given(socket, &reply);
    s_seen.frames = packet_taken(socket, &s_packet) && (s_packet.channel == CHANNEL) && (s_packet.count == 800u) &&
                    (s_packet.bytes[0] == 1u) && (s_packet.bytes[799] == 2u);
    // the request of another stream, one of this stream, and then its end
    const embed_u32 requests[2][2] = {{CHANNEL + 1u, 4000u}, {CHANNEL, 480u}};
    for (int at = 0; at < 2; at += 1)
    {
        reply = message_of(61u, 0xffffffffu);
        put_number(&reply, requests[at][0]);
        put_number(&reply, requests[at][1]);
        packet_given(socket, &reply);
    }
    reply = message_of(64u, 0xffffffffu);
    put_number(&reply, CHANNEL);
    packet_given(socket, &reply);
    (void)packet_taken(socket, &s_packet);
}

static void output_put(Packet *packet, embed_u32 number, const char *id, const char *name)
{
    put_number(packet, number);
    put_text(packet, id);
    if (name != EMBED_NULL)
    {
        put_text(packet, name);
    }
    else
    {
        put_byte(packet, 'N');
    }
    const embed_u8 middle[] = {'a', 9u, 2u, 0u, 0u, 0xbbu, 0x80u, 'm', 2u, 1u, 2u};
    put(packet, middle, EMBED_SIZEOF(middle));
    put_number(packet, 3u);
    const embed_u8 level[] = {'v', 2u, 0u, 1u, 0u, 0u, 0u, 1u, 0u, 0u, '1'};
    put(packet, level, EMBED_SIZEOF(level));
    put_number(packet, number);
    put_text(packet, "monitor");
    const embed_u8 late[] = {'U', 0u, 0u, 0u, 0u, 0u, 0u, 0u, 9u, 'N'};
    put(packet, late, EMBED_SIZEOF(late));
    put_number(packet, 0u);
}

// The second client: the list of three outputs, and the middle one has no name for a person
static void list_served(int socket)
{
    static Packet s_packet;
    const Packet want = message_of(22u, 22u);
    s_seen.list = entered(socket) && packet_taken(socket, &s_packet) && same(&s_packet, &want);
    Packet reply = message_of(2u, 22u);
    output_put(&reply, 1u, "card.left", "The Left Card");
    output_put(&reply, 2u, "card.middle", EMBED_NULL);
    output_put(&reply, 3u, "card.right", "The Right Card");
    packet_given(socket, &reply);
    (void)packet_taken(socket, &s_packet);
}

// a list with an item of a type that no protocol has, which ends the read at the outputs before it
static void damage_served(int socket)
{
    static Packet s_packet;
    (void)entered(socket);
    (void)packet_taken(socket, &s_packet);
    Packet reply = message_of(2u, 22u);
    output_put(&reply, 1u, "card.left", "The Left Card");
    put_number(&reply, 2u);
    put_byte(&reply, 't');
    put(&reply, "no end", 6u);
    packet_given(socket, &reply);
    (void)packet_taken(socket, &s_packet);
}

static int server_run(void *job)
{
    (void)job;
    static void (*const s_served[])(int socket) = {stream_served, list_served, damage_served};
    for (int at = 0; at < 4; at += 1)
    {
        const int socket = kernel_accept(s_seen.listener, EMBED_NULL, EMBED_NULL);
        // the last client gets no answer, and its socket closes
        if (at < 3)
        {
            s_served[at](socket);
        }
        (void)kernel_close(socket);
    }
    return 1;
}

static EmbedTicketRingSlot s_servers_jobs[2];
static JobWorkers s_servers = JOB_WORKERS_INIT(server_run, s_servers_jobs, 1u);

// the socket of the server in the folder `folder`, which is that of the session too
static int listened(const char *folder)
{
    KernelAddressLocal address = {.sun_family = KERNEL_AF_UNIX};
    VerbaLinea line = mmgr_line_over(address.sun_path, EMBED_SIZEOF(address.sun_path));
    mmgr_line_put(&line, folder);
    mmgr_line_put(&line, "/pulse");
    (void)kernel_mkdir(address.sun_path, 0700u);
    mmgr_line_put(&line, "/native");
    s_seen.listener = kernel_socket(KERNEL_AF_UNIX, KERNEL_SOCK_STREAM, 0);
    return (mmgr_line_finish(&line) != 0u) && (s_seen.listener >= 0) &&
           (kernel_bind(s_seen.listener, &address, EMBED_SIZEOF(address)) == 0) &&
           (kernel_listen(s_seen.listener, 4) == 0);
}

static int text_is(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = AUDIO_OUTPUT_BYTES) != 0;
}

static void server_checked(void)
{
    static AudioOutput s_outputs[AUDIO_OUTPUTS];
    SoundServer server;
    embed_atomic_u32 stopped;
    (void)EMBED_ATOMIC_EXCHANGE_32(&stopped, 0u);
    check_that(!sound_server_opened(&server, "", BUFFER_FRAMES, AUDIO_BITS, &stopped) &&
                   (sound_server_listed(s_outputs) == 0u),
               "no server gives a refusal and an empty list");
    char folder[PATH_MAX_LEN];
    check_folder("sound_server", folder);
    int right = (kernel_setenv("XDG_RUNTIME_DIR", folder) == 0) && listened(folder) &&
                (job_workers_started(&s_servers, 1u) != 0u);
    check_that(right, "the server of the check listens");
    if (!right)
    {
        return;
    }
    const embed_u32 ticket = job_workers_push(&s_servers, &s_seen);
    right = sound_server_opened(&server, "gone", BUFFER_FRAMES, AUDIO_WIDE_BITS, &stopped);
    check_that(right && s_seen.login && s_seen.name, "the login has the version and the name of the program");
    check_that(s_seen.refused && s_seen.stream && (server.channel == CHANNEL) && (server.wanted == 800u),
               "a stream on an output that is gone goes to the default one");
    embed_u8 frames[800] = {1u};
    frames[799] = 2u;
    right = sound_server_written(&server, frames, 800u) && (server.wanted == 0u) && sound_server_waited(&server) &&
            (server.wanted == 0u) && sound_server_waited(&server) && (server.wanted == 480u);
    check_that(right && s_seen.frames, "the frames go to the channel of the stream, and a request asks for more");
    check_that(!sound_server_waited(&server), "the end of the stream ends the wait");
    sound_server_closed(&server);
    const unsigned int count = sound_server_listed(s_outputs);
    check_that((count == 2u) && s_seen.list && text_is(s_outputs[0].id, "card.left") &&
                   text_is(s_outputs[0].name, "The Left Card") && text_is(s_outputs[1].id, "card.right") &&
                   text_is(s_outputs[1].name, "The Right Card"),
               "the list has each output that has an id and a name");
    check_that(sound_server_listed(s_outputs) == 1u, "an item that does not fit ends the list");
    check_that(!sound_server_opened(&server, "", BUFFER_FRAMES, AUDIO_BITS, &stopped) && (server.socket < 0),
               "a server that goes away gives a refusal");
    job_workers_waited(&s_servers, ticket);
    // the socket still takes a client, and no thread answers it
    (void)EMBED_ATOMIC_EXCHANGE_32(&stopped, 1u);
    check_that(!sound_server_opened(&server, "", BUFFER_FRAMES, AUDIO_BITS, &stopped),
               "the word ends a wait for an answer");
    (void)kernel_close(s_seen.listener);
}
#endif

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
#if defined(__linux__)
    // no folder of the session is there at first, and the folder of the user can have a server of its own
    (void)kernel_setenv("XDG_RUNTIME_DIR", "/nowhere");
    server_checked();
#else
    check_that(1, "a system with an interface of its own has no sound server");
#endif
    return check_ended();
}

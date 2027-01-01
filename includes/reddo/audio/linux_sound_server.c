// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// linux_sound_server.c: the messages of the native protocol of PulseAudio, version 12 (linux_sound_server.h). Each
// server since 2007 takes that version, and PipeWire takes it too. A later one only has more in each message.
//
// A packet has a head of five numbers: its bytes, its channel, an offset of two numbers, and its flags. Each number has
// its high byte first. The packets of the channel SERVER_CONTROL have a message, and those of another channel have
// frames. A message is a run of items, each after a byte that tells its type. Its first two items are the command and
// the tag, and the answer has the same tag.
//
// The server knows the user from the socket, and thus the login sends an empty cookie
#if defined(__linux__)
#include "linux_sound_server.h"

#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "platform/posix/posix_kernel.h"

#define SERVER_VERSION 12u
#define SERVER_COOKIE 256u
#define SERVER_CONTROL 0xffffffffu
#define SERVER_NONE 0xffffffffu
#define SERVER_HEAD 20u
// the bytes of the message of a server at most. The rest of a longer one goes away
#define SERVER_TEXT 16384u
// the milliseconds after which a wait looks at the word that stops it, and the waits for the answer of a server
#define SERVER_WAIT_MS 50
#define SERVER_WAITS 60u

// the commands
#define SERVER_ERROR 0u
#define SERVER_REPLY 2u
#define SERVER_STREAM 3u
#define SERVER_LOGIN 8u
#define SERVER_NAME 9u
#define SERVER_OUTPUTS 22u
#define SERVER_REQUEST 61u
#define SERVER_EMPTY 63u
#define SERVER_STREAM_ENDED 64u

// the bytes that tell the type of an item
#define ITEM_TEXT 't'
#define ITEM_TEXT_NONE 'N'
#define ITEM_NUMBER 'L'
#define ITEM_BYTE 'B'
#define ITEM_WIDE 'R'
#define ITEM_WIDE_SIGNED 'r'
#define ITEM_TIME 'U'
#define ITEM_SAMPLES 'a'
#define ITEM_CHANNELS 'm'
#define ITEM_LEVELS 'v'
#define ITEM_BYTES 'x'
#define ITEM_YES '1'
#define ITEM_NO '0'

// samples of 16 bits and of 32 bits with the low byte first, the places of the left and the right channel, and the
// whole level
#define SERVER_S16_LE 3u
#define SERVER_S32_LE 7u
#define SERVER_LEFT 1u
#define SERVER_RIGHT 2u
#define SERVER_LEVEL 0x10000u
// the switches at the end of a new stream, which are all off
#define SERVER_SWITCHES 7u
// the items of an output in the list, and the places of its name and of the name that a person reads
#define OUTPUT_ITEMS 13u
#define OUTPUT_ID 1u
#define OUTPUT_NAME 2u

// a message: its bytes, the place of the next item and the end. `whole` is 0 after an item that does not fit
typedef struct
{
    embed_u8 *bytes;
    embed_u32 at;
    embed_u32 end;
    int whole;
} ServerText;

static void number_put(embed_u8 *out, embed_u32 value)
{
    (void)EMBED_CALL(magna_extremitas.wr, EndianCfg, .dst = out, .val = value, .width = MMGR_ENDIAN_32);
}

static embed_u32 number_at(const embed_u8 *bytes)
{
    // a load of 32 bits fits the answer
    return (embed_u32)EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = bytes, .width = MMGR_ENDIAN_32);
}

// `count` bytes onto `text`, those at `from` or zeros for EMBED_NULL
static void bytes_put(ServerText *text, const void *from, embed_u32 count)
{
    text->whole = text->whole && (count <= (text->end - text->at));
    if (!text->whole || (count == 0u))
    {
        return;
    }
    if (from != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = text->bytes + text->at, .src = from, .bytes = count);
    }
    else
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = text->bytes + text->at, .val = 0, .bytes = count);
    }
    text->at += count;
}

static void byte_put(ServerText *text, embed_u8 value)
{
    bytes_put(text, &value, 1u);
}

static void wide_put(ServerText *text, embed_u32 value)
{
    embed_u8 bytes[4];
    number_put(bytes, value);
    bytes_put(text, bytes, 4u);
}

static void item_number(ServerText *text, embed_u32 value)
{
    byte_put(text, ITEM_NUMBER);
    wide_put(text, value);
}

// the text `value` as an item, or the item of no text for an empty one
static void item_text(ServerText *text, const char *value)
{
    if (value[0] == '\0')
    {
        byte_put(text, ITEM_TEXT_NONE);
        return;
    }
    byte_put(text, ITEM_TEXT);
    // the name of an output and that of a program are below AUDIO_OUTPUT_BYTES
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = value, .cap = AUDIO_OUTPUT_BYTES - 1u);
    bytes_put(text, value, (embed_u32)length);
    byte_put(text, 0u);
}

// The next item of `text`. The answer is the place of its bytes after the type, or EMBED_NULL for an item that is not
// of the type `type`, where `type` is not 0
static const embed_u8 *item_next(ServerText *text, embed_u8 type)
{
    if (!text->whole || (text->at >= text->end))
    {
        text->whole = 0;
        return EMBED_NULL;
    }
    const embed_u8 *const from = text->bytes + text->at + 1u;
    const embed_u32 left = text->end - text->at - 1u;
    const embed_u8 own = text->bytes[text->at];
    const embed_u32 first = (left != 0u) ? from[0] : 0u;
    embed_u32 size = 0u;
    switch (own)
    {
    case ITEM_TEXT:
        // the length is below the bytes of the message
        size = (embed_u32)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = (const char *)from, .cap = left) + 1u;
        break;
    case ITEM_NUMBER:
        size = 4u;
        break;
    case ITEM_BYTE:
        size = 1u;
        break;
    case ITEM_WIDE:
    case ITEM_WIDE_SIGNED:
    case ITEM_TIME:
        size = 8u;
        break;
    case ITEM_SAMPLES:
        size = 6u;
        break;
    case ITEM_CHANNELS:
        size = 1u + first;
        break;
    case ITEM_LEVELS:
        size = 1u + (4u * first);
        break;
    case ITEM_TEXT_NONE:
    case ITEM_YES:
    case ITEM_NO:
        break;
    default:
        text->whole = 0;
        break;
    }
    text->whole = text->whole && (size <= left);
    text->at += 1u + size;
    return (text->whole && ((type == 0u) || (type == own))) ? from : EMBED_NULL;
}

// the next item of `text`, which is a number. Another item ends the read
static embed_u32 number_next(ServerText *text)
{
    const embed_u8 *const from = item_next(text, ITEM_NUMBER);
    text->whole = from != EMBED_NULL;
    return (from != EMBED_NULL) ? number_at(from) : 0u;
}

static int server_stopped(const SoundServer *server)
{
    return (server->stopped != EMBED_NULL) && (EMBED_ATOMIC_LOAD(server->stopped) != 0u);
}

// The wait for the socket of `server` to be ready for `events`. `waits` is the count of the waits, 0 for no end
static int server_ready(const SoundServer *server, short events, embed_u32 waits)
{
    for (embed_u32 at = 0u; ((waits == 0u) || (at < waits)) && !server_stopped(server); at += 1u)
    {
        KernelWait wait = {.fd = server->socket, .events = events};
        const int ready = kernel_poll(&wait, 1u, SERVER_WAIT_MS);
        if (ready > 0)
        {
            return 1;
        }
        if ((ready < 0) && (kernel_error_last() != KERNEL_EINTR))
        {
            return 0;
        }
    }
    return 0;
}

// `count` bytes from the server into `out`
static int server_read(const SoundServer *server, void *out, embed_u32 count, embed_u32 waits)
{
    embed_u32 done = 0u;
    while (done < count)
    {
        if (!server_ready(server, KERNEL_POLLIN, waits))
        {
            return 0;
        }
        const kernel_ssize got = kernel_recv(server->socket, (embed_u8 *)out + done, count - done, 0);
        if ((got == 0) || ((got < 0) && (kernel_error_last() != KERNEL_EINTR)))
        {
            return 0;
        }
        // the kernel gives no more bytes than the count
        done += (got > 0) ? (embed_u32)got : 0u;
    }
    return 1;
}

// `count` bytes at `from` to the server
static int server_sent(const SoundServer *server, const void *from, embed_u32 count)
{
    embed_u32 done = 0u;
    while (done < count)
    {
        if (!server_ready(server, KERNEL_POLLOUT, 0u))
        {
            return 0;
        }
        const kernel_ssize put =
            kernel_send(server->socket, (const embed_u8 *)from + done, count - done, KERNEL_MSG_NOSIGNAL);
        if ((put < 0) && (kernel_error_last() != KERNEL_EINTR))
        {
            return 0;
        }
        done += (put > 0) ? (embed_u32)put : 0u;
    }
    return 1;
}

// the head of a packet of `bytes` bytes on `channel`, to the server
static int head_sent(const SoundServer *server, embed_u32 channel, embed_u32 bytes)
{
    embed_u8 head[SERVER_HEAD] = {0u};
    number_put(head, bytes);
    number_put(head + 4, channel);
    return server_sent(server, head, SERVER_HEAD);
}

// The next packet of the server into the `room` bytes at `bytes`, and the message of it into `text`. What does not fit
// goes away. A packet with no message gives an empty one
static int packet_read(const SoundServer *server, ServerText *text, embed_u8 *bytes, embed_u32 room, embed_u32 waits)
{
    embed_u8 head[SERVER_HEAD];
    *text = (ServerText){.bytes = bytes, .whole = 1};
    if (!server_read(server, head, SERVER_HEAD, waits))
    {
        return 0;
    }
    const embed_u32 size = number_at(head);
    const embed_u32 kept = (size < room) ? size : room;
    int whole = server_read(server, bytes, kept, waits);
    for (embed_u32 done = kept; whole && (done < size);)
    {
        embed_u8 away[256];
        const embed_u32 run = ((size - done) < EMBED_SIZEOF(away)) ? (size - done) : (embed_u32)EMBED_SIZEOF(away);
        whole = server_read(server, away, run, waits);
        done += run;
    }
    text->end = (number_at(head + 4) == SERVER_CONTROL) ? kept : 0u;
    return whole;
}

// a new message of the command `command` in the `SERVER_TEXT` bytes at `bytes`. The command is its tag too
static ServerText message_begun(embed_u8 *bytes, embed_u32 command)
{
    ServerText text = {.bytes = bytes, .end = SERVER_TEXT, .whole = 1};
    item_number(&text, command);
    item_number(&text, command);
    return text;
}

// The message `text` to the server, and its answer into `text`, after the command and the tag. The answer is 0 where
// the server refuses it or says nothing
static int message_asked(const SoundServer *server, ServerText *text)
{
    const embed_u32 tag = number_at(text->bytes + 1);
    embed_u8 *const bytes = text->bytes;
    if (!text->whole || !head_sent(server, SERVER_CONTROL, text->at) || !server_sent(server, bytes, text->at))
    {
        return 0;
    }
    while (packet_read(server, text, bytes, SERVER_TEXT, SERVER_WAITS))
    {
        const embed_u32 command = number_next(text);
        const embed_u32 own = number_next(text);
        if (text->whole && (own == tag) && ((command == SERVER_REPLY) || (command == SERVER_ERROR)))
        {
            return command == SERVER_REPLY;
        }
    }
    return 0;
}

void sound_program_named(char *out)
{
    out[0] = '\0';
    const int file = kernel_open("/proc/self/comm", KERNEL_O_RDONLY | KERNEL_O_CLOEXEC, 0);
    if (file < 0)
    {
        return;
    }
    const kernel_ssize got = kernel_read(file, out, AUDIO_OUTPUT_BYTES - 1u);
    // the name ends with a line end
    out[(got > 0) ? (got - 1) : 0] = '\0';
    (void)kernel_close(file);
}

// The socket of the server of the user, connected, into `server`. Its folder is that of the session, or the one that a
// system gives each user
static int server_connected(SoundServer *server)
{
    KernelAddressLocal address = {.sun_family = KERNEL_AF_UNIX};
    const char *const folder = kernel_getenv("XDG_RUNTIME_DIR");
    VerbaLinea path = mmgr_line_over(address.sun_path, EMBED_SIZEOF(address.sun_path));
    if ((folder != EMBED_NULL) && (folder[0] != '\0'))
    {
        mmgr_line_put(&path, folder);
    }
    else
    {
        mmgr_line_put(&path, "/run/user/");
        mmgr_line_decimal(&path, kernel_getuid(), 1u);
    }
    mmgr_line_put(&path, "/pulse/native");
    server->socket = (mmgr_line_finish(&path) != 0u) ? kernel_socket(KERNEL_AF_UNIX, KERNEL_SOCK_STREAM, 0) : -1;
    if (server->socket < 0)
    {
        return 0;
    }
    if (kernel_connect(server->socket, &address, EMBED_SIZEOF(address)) != 0)
    {
        sound_server_closed(server);
        return 0;
    }
    return 1;
}

// the login to the server with the name of this program. `bytes` has SERVER_TEXT bytes for the messages
static int server_entered(const SoundServer *server, embed_u8 *bytes)
{
    ServerText text = message_begun(bytes, SERVER_LOGIN);
    item_number(&text, SERVER_VERSION);
    byte_put(&text, ITEM_BYTES);
    wide_put(&text, SERVER_COOKIE);
    bytes_put(&text, EMBED_NULL, SERVER_COOKIE);
    if (!message_asked(server, &text))
    {
        return 0;
    }
    char name[AUDIO_OUTPUT_BYTES];
    sound_program_named(name);
    text = message_begun(bytes, SERVER_NAME);
    item_text(&text, name);
    return message_asked(server, &text);
}

// a stream on the output `id` of the server, whose name is that of this program
static int stream_made(SoundServer *server, embed_u8 *bytes, const char *id, embed_u32 frames, embed_u32 bits)
{
    const embed_u32 buffer = frames * AUDIO_CHANNELS * bits / 8u;
    char name[AUDIO_OUTPUT_BYTES];
    sound_program_named(name);
    ServerText text = message_begun(bytes, SERVER_STREAM);
    item_text(&text, name);
    byte_put(&text, ITEM_SAMPLES);
    byte_put(&text, (bits == AUDIO_WIDE_BITS) ? SERVER_S32_LE : SERVER_S16_LE);
    byte_put(&text, AUDIO_CHANNELS);
    wide_put(&text, AUDIO_RATE);
    byte_put(&text, ITEM_CHANNELS);
    byte_put(&text, AUDIO_CHANNELS);
    byte_put(&text, SERVER_LEFT);
    byte_put(&text, SERVER_RIGHT);
    // the output goes by its name, and thus it has no number
    item_number(&text, SERVER_NONE);
    item_text(&text, id);
    // the most bytes of the buffer, which the server picks. The stream starts at once
    item_number(&text, SERVER_NONE);
    byte_put(&text, ITEM_NO);
    item_number(&text, buffer);
    // the server picks the bytes before the start. It asks for more at each fourth part of the buffer
    item_number(&text, SERVER_NONE);
    item_number(&text, buffer / 4u);
    item_number(&text, 0u);
    byte_put(&text, ITEM_LEVELS);
    byte_put(&text, AUDIO_CHANNELS);
    wide_put(&text, SERVER_LEVEL);
    wide_put(&text, SERVER_LEVEL);
    for (embed_u32 at = 0u; at < SERVER_SWITCHES; at += 1u)
    {
        byte_put(&text, ITEM_NO);
    }
    if (!message_asked(server, &text))
    {
        return 0;
    }
    server->channel = number_next(&text);
    (void)number_next(&text);
    server->wanted = number_next(&text);
    return text.whole;
}

int sound_server_opened(SoundServer *server, const char *id, embed_u32 frames, embed_u32 bits,
                        const embed_atomic_u32 *stopped)
{
    *server = (SoundServer){.socket = -1, .stopped = stopped};
    embed_u8 *const bytes = (embed_u8 *)g_platform_guard->temporary_buf_alloc(SERVER_TEXT, g_game_owner);
    if (bytes == EMBED_NULL)
    {
        return 0;
    }
    const int plays = server_connected(server) && server_entered(server, bytes) &&
                      (stream_made(server, bytes, id, frames, bits) ||
                       ((id[0] != '\0') && stream_made(server, bytes, "", frames, bits)));
    g_platform_guard->buf_release(bytes, g_game_owner);
    if (!plays)
    {
        sound_server_closed(server);
    }
    return plays;
}

int sound_server_waited(SoundServer *server)
{
    // a request has four numbers, and the rest of a longer message has no use here
    embed_u8 bytes[32];
    ServerText text;
    if (!packet_read(server, &text, bytes, EMBED_SIZEOF(bytes), 0u))
    {
        return 0;
    }
    if (text.end == 0u)
    {
        return 1;
    }
    const embed_u32 command = number_next(&text);
    (void)number_next(&text);
    if ((command != SERVER_REQUEST) && (command != SERVER_EMPTY) && (command != SERVER_STREAM_ENDED))
    {
        return 1;
    }
    const int own = number_next(&text) == server->channel;
    if (command == SERVER_STREAM_ENDED)
    {
        return !own;
    }
    if (command == SERVER_EMPTY)
    {
        server->empty += own ? 1u : 0u;
        return 1;
    }
    const embed_u32 wanted = number_next(&text);
    server->wanted += (own && text.whole) ? wanted : 0u;
    return 1;
}

int sound_server_written(SoundServer *server, const void *frames, embed_u32 bytes)
{
    const int whole = head_sent(server, server->channel, bytes) && server_sent(server, frames, bytes);
    server->wanted -= (bytes < server->wanted) ? bytes : server->wanted;
    return whole;
}

void sound_server_closed(SoundServer *server)
{
    if (server->socket >= 0)
    {
        (void)kernel_close(server->socket);
        server->socket = -1;
    }
}

// the text `from` of an item into `out` of AUDIO_OUTPUT_BYTES bytes, or 0 where it does not fit whole or is not there
static int name_put(char *out, const embed_u8 *from)
{
    if (from == EMBED_NULL)
    {
        return 0;
    }
    const char *const text = (const char *)from;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = AUDIO_OUTPUT_BYTES);
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = out, .src = text, .cap = AUDIO_OUTPUT_BYTES);
    return (length != 0u) && (length < AUDIO_OUTPUT_BYTES);
}

unsigned int sound_server_listed(AudioOutput *outputs)
{
    SoundServer server = {.socket = -1};
    unsigned int count = 0u;
    embed_u8 *const bytes = (embed_u8 *)g_platform_guard->temporary_buf_alloc(SERVER_TEXT, g_game_owner);
    if (bytes == EMBED_NULL)
    {
        return 0u;
    }
    if (server_connected(&server) && server_entered(&server, bytes))
    {
        ServerText text = message_begun(bytes, SERVER_OUTPUTS);
        int more = message_asked(&server, &text);
        while (more && (count < AUDIO_OUTPUTS) && (text.at < text.end))
        {
            int named = 1;
            for (embed_u32 item = 0u; item < OUTPUT_ITEMS; item += 1u)
            {
                const embed_u8 *const from =
                    item_next(&text, ((item == OUTPUT_ID) || (item == OUTPUT_NAME)) ? ITEM_TEXT : 0u);
                named = ((item != OUTPUT_ID) || name_put(outputs[count].id, from)) && named;
                named = ((item != OUTPUT_NAME) || name_put(outputs[count].name, from)) && named;
            }
            more = text.whole;
            count += (more && named) ? 1u : 0u;
        }
    }
    sound_server_closed(&server);
    g_platform_guard->buf_release(bytes, g_game_owner);
    return count;
}
#endif

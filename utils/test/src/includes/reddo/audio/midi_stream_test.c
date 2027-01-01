// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_stream_test.c: the check of the bytes of a MIDI port. Each message arrives as it was, in pieces of each size.
// The
// forms of a cable are there too. One is a message with no status of its own, one is a clock inside a message, and one
// is a message that breaks off. Two ports speak at one time. A flood and a port that goes away leave no key down
#include "../../../../../../includes/reddo/audio/midi_stream.h"
#include "../../../check/check.h"
#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

static MidiDevice s_device;
static MidiStream s_streams[2];
static embed_u32 s_places;

// a device with its two ports joined
static void begun(void)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_device, .val = 0, .bytes = EMBED_SIZEOF(s_device));
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_streams, .val = 0, .bytes = EMBED_SIZEOF(s_streams));
    s_places += 2u;
    (void)midi_stream_joined(&s_streams[0], s_places);
    (void)midi_stream_joined(&s_streams[1], s_places + 1u);
}

static int taken(MidiMessage *message)
{
    return midi_stream_taken(&s_device, s_streams, 2u, message);
}

static int comes(embed_u32 status, embed_u32 first, embed_u32 second)
{
    MidiMessage message = {0};
    return taken(&message) && (message.status == status) && (message.first == first) && (message.second == second);
}

static int none_comes(void)
{
    MidiMessage message = {0};
    return !taken(&message);
}

// the exclusive message that comes next has the `length` bytes at `bytes` after its f0
static int exclusive_comes(const embed_u8 *bytes, embed_u32 length)
{
    MidiMessage message = {0};
    return taken(&message) && (message.status == 0xf0u) && (message.length == length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = message.bytes, .other = bytes, .bytes = length) == 0);
}

#define PUT(stream_, ...)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        static const embed_u8 s_bytes[] = {__VA_ARGS__};                                                               \
        midi_stream_put(&s_streams[stream_], s_bytes, (embed_u32)EMBED_SIZEOF(s_bytes));                               \
    } while (0)

// The bytes have each form of a cable. They go in with a cut at each place, and then in pieces of each size
static void pieces_checked(void)
{
    static const embed_u8 s_cable[] = {0x93u, 60u,   100u,  62u,   101u,  0xf8u, 0xc5u, 7u,    8u,    0xe0u,
                                       0xfeu, 1u,    0xf8u, 64u,   0xf0u, 0x41u, 0xf8u, 0x10u, 0x42u, 0x12u,
                                       0x40u, 0x00u, 0x7fu, 0x00u, 0x41u, 0xf7u, 5u,    6u,    0xb1u, 7u,
                                       0x80u, 60u,   0u,    0xf2u, 1u,    2u,    3u,    0x93u, 60u,   0u};
    static const embed_u8 s_exclusive[] = {0x41u, 0x10u, 0x42u, 0x12u, 0x40u, 0x00u, 0x7fu, 0x00u, 0x41u, 0xf7u};
    const embed_u32 size = (embed_u32)EMBED_SIZEOF(s_cable);
    int right = 1;
    for (embed_u32 each = 1u; each < (size * 2u); each += 1u)
    {
        begun();
        const embed_u32 cut = (each < size) ? each : (each - size + 1u);
        for (embed_u32 at = 0u; at < size;)
        {
            const embed_u32 run = ((each < size) && (at != 0u)) ? (size - at) : cut;
            const embed_u32 count = (run < (size - at)) ? run : (size - at);
            midi_stream_put(&s_streams[0], s_cable + at, count);
            at += count;
        }
        right = right && comes(0x93u, 60u, 100u) && comes(0x93u, 62u, 101u) && comes(0xc5u, 7u, 0u) &&
                comes(0xc5u, 8u, 0u) && comes(0xe0u, 1u, 64u) &&
                exclusive_comes(s_exclusive, (embed_u32)EMBED_SIZEOF(s_exclusive)) && comes(0x80u, 60u, 0u) &&
                comes(0x93u, 60u, 0u) && none_comes();
    }
    check_that(right, "each form of a cable arrives as its messages, in pieces of each size");
}

static void exclusives_checked(void)
{
    static embed_u8 s_bytes[MIDI_EXCLUSIVE_BYTES + 8u];
    int right = 1;
    for (embed_u32 length = 2u; length < (MIDI_EXCLUSIVE_BYTES + 4u);
         length = (length < 3000u) ? ((length * 2u) + 1u) : (length + 1u))
    {
        begun();
        s_bytes[0] = 0xf0u;
        for (embed_u32 at = 1u; at < length; at += 1u)
        {
            s_bytes[at] = (embed_u8)((at * 11u) & 0x7fu);
        }
        s_bytes[length] = 0xf7u;
        midi_stream_put(&s_streams[0], s_bytes, length + 1u);
        PUT(0, 0x90u, 50u, 1u);
        // one that is too long does not arrive, and the message after it does
        right = right && ((length >= MIDI_EXCLUSIVE_BYTES) || exclusive_comes(s_bytes + 1, length)) &&
                comes(0x90u, 50u, 1u) && none_comes();
    }
    check_that(right, "an exclusive message of each length arrives whole, and a longer one does not");

    begun();
    PUT(0, 0xf0u, 1u, 2u);
    right = none_comes();
    PUT(1, 0xf0u, 3u, 4u, 0xf7u, 0x91u, 70u, 9u);
    right = right && comes(0x91u, 70u, 9u) && none_comes();
    PUT(0, 5u, 0xf7u);
    static const embed_u8 s_first[] = {1u, 2u, 5u, 0xf7u};
    right = right && exclusive_comes(s_first, 4u);
    PUT(1, 0xf0u, 3u, 4u, 0xf7u);
    static const embed_u8 s_second[] = {3u, 4u, 0xf7u};
    right = right && exclusive_comes(s_second, 3u) && none_comes();
    check_that(right, "the exclusive messages of two ports do not go into each other");

    begun();
    PUT(0, 0xf0u, 1u, 2u, 0x90u, 60u, 5u, 0xf0u, 9u, 0xf6u, 0xf0u, 3u, 4u, 0xf7u);
    right = comes(0x90u, 60u, 5u) && exclusive_comes(s_second, 3u) && none_comes();
    PUT(0, 0xf0u, 1u);
    right = right && none_comes();
    midi_stream_left(&s_streams[0]);
    right = right && comes(0x80u, 60u, 64u) && none_comes();
    PUT(1, 0xf0u, 3u, 4u, 0xf7u);
    right = right && exclusive_comes(s_second, 3u) && none_comes();
    check_that(right, "an exclusive message that breaks off is not there, and the next one is");
}

// A port with a sign of life, then one more sign, and then none. `timely` gets 1 where each wait before the end was
// short enough for the sign to last, which is SIGN_NS
#define SIGN_NS 420000000ULL
static int sense_ends(int *timely)
{
    begun();
    embed_u64 sign = platform_clock_ns();
    PUT(0, 0xfeu, 0x90u, 60u, 9u);
    PUT(1, 0x90u, 61u, 9u);
    int right = comes(0x90u, 60u, 9u) && comes(0x90u, 61u, 9u) && none_comes();
    platform_paused(300u);
    const embed_u64 next = platform_clock_ns();
    PUT(0, 0xfeu);
    right = right && none_comes();
    *timely = (platform_clock_ns() - sign) < SIGN_NS;
    sign = next;
    platform_paused(300u);
    right = right && none_comes();
    *timely = *timely && ((platform_clock_ns() - sign) < SIGN_NS);
    platform_paused(200u);
    return right && comes(0x80u, 60u, 64u) && none_comes();
}

static void leaves_checked(void)
{
    begun();
    PUT(0, 0x90u, 60u, 9u, 64u, 9u, 0xb0u, 64u, 127u);
    PUT(1, 0x90u, 60u, 9u);
    int right = comes(0x90u, 60u, 9u) && comes(0x90u, 64u, 9u) && comes(0xb0u, 64u, 127u) && comes(0x90u, 60u, 9u) &&
                none_comes();
    // the bytes before the end of a port arrive before its keys go up
    PUT(0, 0x90u, 61u, 9u);
    midi_stream_left(&s_streams[0]);
    right = right && comes(0x90u, 61u, 9u);
    embed_u32 ups = 0u;
    MidiMessage message = {0};
    while (right && taken(&message) && (ups < 9u))
    {
        ups += (message.status == 0x80u) ? 1u : 0u;
        right = (message.status == 0x80u) || ((message.status == 0xb0u) && (message.first == 121u));
    }
    right = right && (ups == 3u) && (EMBED_ATOMIC_LOAD(&s_streams[0].state) == MIDI_STREAM_FREE) &&
            midi_stream_joined(&s_streams[0], s_places + 7u);
    // the same place with another port, and the other port still has its key
    PUT(0, 0x92u, 1u, 2u);
    right = right && comes(0x92u, 1u, 2u) && none_comes();
    midi_stream_left(&s_streams[1]);
    right = right && comes(0x80u, 60u, 64u) && none_comes();
    check_that(right, "a port that goes away lifts its own keys alone, and another one can take its stream");

    // A busy machine can sleep past the end of the sign of life. Such a try says nothing, and another one comes
    int timely = 0;
    for (embed_u32 tries = 0u; !timely && (tries < 20u); tries += 1u)
    {
        right = sense_ends(&timely);
    }
    check_that(right && timely, "a port whose sign of life stops lifts its own keys alone");
}

// the notes that go over from the one thread to the other, and 1 where the first thread has to end
#define FLOOD_NOTES 200000u
static embed_atomic_u32 s_flood_ends;

static int flood_run(void *job)
{
    (void)job;
    while (EMBED_ATOMIC_LOAD(&s_flood_ends) == 0u)
    {
        PUT(0, 0x90u, 40u, 9u);
        PUT(0, 0xf0u, 1u, 2u, 3u, 0xf7u);
        PUT(0, 0x90u, 40u, 0u);
    }
    return 1;
}

static EmbedTicketRingSlot s_floods_jobs[2];
static JobWorkers s_floods = JOB_WORKERS_INIT(flood_run, s_floods_jobs, 1u);

static void floods_checked(void)
{
    begun();
    PUT(0, 0x95u, 40u, 9u);
    for (embed_u32 at = 0u; at < (MIDI_PIECES * 2u); at += 1u)
    {
        PUT(0, 0xb5u, 7u, 9u);
    }
    PUT(0, 0x85u, 40u, 0u);
    MidiMessage message = {0};
    embed_u32 count = 0u;
    int right = 1;
    while (taken(&message))
    {
        right = message.status != 0xb5u;
        count += 1u;
    }
    // the ring has its pieces, and after the last of them the key goes up
    right = right && (count == (MIDI_PIECES + 1u)) && (message.status == 0x85u) && (message.first == 40u);
    PUT(0, 0x95u, 41u, 9u);
    right = right && comes(0x95u, 41u, 9u) && none_comes();
    check_that(right, "a flood lifts the keys, and the next message arrives");

    // The status of a message finds no room, and its two bytes come when there is some. They belong to no message then
    begun();
    for (embed_u32 at = 0u; at < MIDI_PIECES; at += 1u)
    {
        PUT(0, 0xb5u, 7u, 9u);
    }
    PUT(0, 0x95u);
    right = comes(0xb5u, 7u, 9u) && comes(0xb5u, 7u, 9u) && comes(0xb5u, 7u, 9u);
    PUT(0, 41u, 9u);
    while (taken(&message))
    {
        right = right && (message.status == 0xb5u) && (message.first == 7u);
    }
    check_that(right, "the rest of a message whose first part is lost goes into no other message");

    // another thread gives the bytes, as the system does, and much faster than a cable
    begun();
    right = job_workers_started(&s_floods, 1u) != 0u;
    // the job reads the word that ends it, and nothing of its caller
    const embed_u32 ticket = right ? job_workers_push(&s_floods, &s_flood_ends) : 0u;
    const int floods = right;
    int down = 0;
    embed_u32 notes = 0u;
    // the last pass comes after the end of the thread, and it has the rest of its bytes
    for (embed_u32 over = 0u; right && (over < 2u);)
    {
        while (right && taken(&message))
        {
            if (message.status == 0xf0u)
            {
                right = (message.length == 4u) && (message.bytes[0] == 1u) && (message.bytes[3] == 0xf7u);
                continue;
            }
            right = ((message.status == 0x90u) || (message.status == 0x80u)) && (message.first == 40u);
            down = (message.status == 0x90u) && (message.second != 0u);
            notes += 1u;
            if (notes == FLOOD_NOTES)
            {
                EMBED_ATOMIC_STORE(&s_flood_ends, 1u);
            }
        }
        if ((over != 0u) || (notes >= FLOOD_NOTES))
        {
            over += 1u;
            job_workers_waited(&s_floods, ticket);
        }
    }
    EMBED_ATOMIC_STORE(&s_flood_ends, 1u);
    if (floods)
    {
        job_workers_waited(&s_floods, ticket);
    }
    check_that(right && !down && (notes >= FLOOD_NOTES), "no message of another thread breaks, and no key stays down");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    pieces_checked();
    exclusives_checked();
    leaves_checked();
    floods_checked();
    return check_ended();
}

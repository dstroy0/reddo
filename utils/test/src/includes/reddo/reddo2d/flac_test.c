// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// flac_test.c: the check of the sound of an MP4 file and of its head. Each sound goes through the writer of FLAC, and a
// reader here makes it again from the text of RFC 9639. It must get each sample back.
//
// The head of an MP4 file must have the size that the writer says before. Its boxes must fill the ones round them, and
// the places in them must be those of the call
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "endian/endian.h"
#include "formats/flac/flac.h"
#include "formats/mp4/mp4.h"
#include "platform/platform_pool.h"

#define SOUND_SAMPLES 10000u
#define SOUND_RATE 48000u
#define CHANNELS 2u
// the bytes of a sample in both channels with no code
#define SAMPLE_BYTES 4u

// A sound: its name, its samples, and the most bytes that it takes for each 100 bytes with no code
typedef struct
{
    const char *name;
    int (*value)(unsigned int at, unsigned int channel);
    unsigned int most;
} Sound;

// the reader of the bits of a frame
typedef struct
{
    const unsigned char *from;
    unsigned long long at;
} Bits;

static short s_samples[SOUND_SAMPLES * CHANNELS];
static int s_lanes[CHANNELS][FLAC_BLOCK];
static EMBED_ALIGN(MMGR_ALIGN_BYTES) unsigned char s_cell[FLAC_CELL];
static unsigned char s_frame[FLAC_FRAME];
static unsigned char s_head[4096];

// a number that looks like chance, from its place alone
static unsigned int chance(unsigned int at)
{
    unsigned int value = (at * 2654435769u) + 12345u;
    value ^= value >> 15u;
    value *= 2246822519u;
    value ^= value >> 13u;
    return value;
}

static int quiet(unsigned int at, unsigned int channel)
{
    (void)at;
    (void)channel;
    return 0;
}

static int level(unsigned int at, unsigned int channel)
{
    (void)at;
    return (channel == 0u) ? -1234 : 32767;
}

static int tone(unsigned int at, unsigned int channel)
{
    const double left = arith_sin(at * 0.031) + (0.5 * arith_sin(at * 0.0707));
    // the sum is below 1.5, and thus the sample fits
    return (int)(((channel == 0u) ? left : ((0.9 * left) + (0.1 * arith_sin(at * 0.2)))) * 15000.0);
}

static int same(unsigned int at, unsigned int channel)
{
    (void)channel;
    return tone(at, 0u);
}

static int noise(unsigned int at, unsigned int channel)
{
    // the low 16 bits less the half of their range
    return (int)(chance((at * 2u) + channel) & 0xffffu) - 32768;
}

static int jumps(unsigned int at, unsigned int channel)
{
    // the widest steps that 16 bits have, against each other in the two channels
    return (((at + channel) & 1u) != 0u) ? 32767 : -32768;
}

static int clicks(unsigned int at, unsigned int channel)
{
    return ((at % 997u) == (channel * 100u)) ? 30000 : ((int)(chance(at) & 3u) - 1);
}

static const Sound s_sounds[] = {{"quiet", quiet, 1u},   {"level", level, 1u},   {"tone", tone, 45u},
                                 {"same", same, 25u},    {"noise", noise, 101u}, {"jumps", jumps, 101u},
                                 {"clicks", clicks, 26u}};

static unsigned long long bits_read(Bits *bits, unsigned int count)
{
    unsigned long long value = 0ULL;
    for (unsigned int bit = 0u; bit < count; bit += 1u)
    {
        value = (value << 1u) | ((bits->from[bits->at / 8u] >> (7u - (bits->at % 8u))) & 1u);
        bits->at += 1ULL;
    }
    return value;
}

static int signed_read(Bits *bits, unsigned int count)
{
    const long long value = (long long)bits_read(bits, count);
    // a sample has 17 bits at most
    return (int)((value >= (1LL << (count - 1u))) ? (value - (1LL << count)) : value);
}

// the CRC of `bytes` bytes, a bit a step, with the polynomial `poly` of `width` bits
static unsigned int crc_of(const unsigned char *data, unsigned long long bytes, unsigned int poly, unsigned int width)
{
    unsigned int crc = 0u;
    for (unsigned long long bit = 0ULL; bit < (bytes * 8ULL); bit += 1ULL)
    {
        const unsigned int in = (data[bit / 8ULL] >> (7u - (bit % 8ULL))) & 1u;
        const unsigned int out = ((crc >> (width - 1u)) & 1u) ^ in;
        crc = ((crc << 1u) & ((1u << width) - 1u)) ^ ((out != 0u) ? poly : 0u);
    }
    return crc;
}

// the subframe of `count` samples of `depth` bits into `lane`. The answer is 1 where its head is one of the format
static int subframe_read(Bits *bits, int *lane, unsigned int count, unsigned int depth)
{
    const unsigned int kind = (unsigned int)(bits_read(bits, 8u) >> 1u);
    if (kind == 0u)
    {
        const int value = signed_read(bits, depth);
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            lane[at] = value;
        }
        return 1;
    }
    const unsigned int order = (kind == 1u) ? count : (kind - 8u);
    if ((kind != 1u) && ((kind < 8u) || (kind > 12u)))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < order; at += 1u)
    {
        lane[at] = signed_read(bits, depth);
    }
    if (kind == 1u)
    {
        return 1;
    }
    const int method = bits_read(bits, 2u) == 0ULL;
    const unsigned int power = (unsigned int)bits_read(bits, 4u);
    const unsigned int size = count >> power;
    const int parted = ((size << power) == count) && (size > order) && (power <= 8u);
    unsigned int at = order;
    for (unsigned int part = 0u; method && parted && (part < (1u << power)); part += 1u)
    {
        const unsigned int rice = (unsigned int)bits_read(bits, 4u);
        for (; at < ((part + 1u) * size); at += 1u)
        {
            unsigned int folded = 0u;
            while (bits_read(bits, 1u) == 0ULL)
            {
                folded += 1u;
            }
            folded = (folded << rice) | (unsigned int)bits_read(bits, rice);
            const int rest = ((folded & 1u) != 0u) ? (-(int)(folded >> 1u) - 1) : (int)(folded >> 1u);
            static const int s_parts[5][4] = {{0, 0, 0, 0}, {1, 0, 0, 0}, {2, -1, 0, 0}, {3, -3, 1, 0}, {4, -6, 4, -1}};
            int guess = 0;
            for (unsigned int back = 0u; back < order; back += 1u)
            {
                guess += s_parts[order][back] * lane[at - 1u - back];
            }
            lane[at] = guess + rest;
        }
    }
    return method && parted;
}

// 1 where the frame `frame` of `bytes` bytes at s_frame gives the `count` samples from `from` on
static int frame_read(unsigned long long bytes, unsigned int frame, unsigned int from, unsigned int count)
{
    Bits bits = {.from = s_frame};
    int whole = (bits_read(&bits, 16u) == 0xfff8ULL);
    const unsigned int size_code = (unsigned int)bits_read(&bits, 4u);
    whole = whole && (bits_read(&bits, 4u) == 10ULL);
    const unsigned int pair = (unsigned int)bits_read(&bits, 4u);
    whole = whole && (bits_read(&bits, 4u) == 8ULL);
    unsigned long long number = bits_read(&bits, 8u);
    unsigned int after = 0u;
    while ((number & (0x40ULL >> after)) && ((number & 0x80ULL) != 0ULL))
    {
        after += 1u;
    }
    number = (after != 0u) ? (number & (0x3fULL >> after)) : number;
    for (unsigned int left = after; left != 0u; left -= 1u)
    {
        whole = whole && (bits_read(&bits, 2u) == 2ULL);
        number = (number << 6u) | bits_read(&bits, 6u);
    }
    const unsigned int size = (size_code == 12u) ? 4096u : ((unsigned int)bits_read(&bits, 16u) + 1u);
    whole = whole && (number == frame) && (size == count) && ((size_code == 12u) || (size_code == 7u));
    const unsigned int head = crc_of(s_frame, bits.at / 8ULL, 0x07u, 8u);
    whole = whole && (bits_read(&bits, 8u) == head);
    // the difference stands first in the code 9, and second in the codes 8 and 10
    whole = whole && subframe_read(&bits, s_lanes[0], count, (pair == 9u) ? 17u : 16u);
    whole = whole && subframe_read(&bits, s_lanes[1], count, ((pair == 8u) || (pair == 10u)) ? 17u : 16u);
    bits.at = (bits.at + 7ULL) & ~7ULL;
    whole = whole && ((bits.at / 8ULL) == (bytes - 2ULL)) &&
            (bits_read(&bits, 16u) == crc_of(s_frame, bytes - 2ULL, 0x8005u, 16u));
    for (unsigned int at = 0u; whole && (at < count); at += 1u)
    {
        const int one = s_lanes[0][at];
        const int two = s_lanes[1][at];
        const int middle = (one * 2) + (two & 1);
        const int left = (pair == 9u) ? (one + two) : ((pair == 10u) ? ((middle + two) / 2) : one);
        const int right = (pair == 8u) ? (one - two) : ((pair == 10u) ? ((middle - two) / 2) : two);
        whole = (left == s_samples[2u * (from + at)]) && (right == s_samples[(2u * (from + at)) + 1u]);
    }
    return whole;
}

// each frame of the first `count` samples written with numbers from `first` on, and read again
static unsigned long long sound_checked(const char *name, unsigned int count, unsigned int first)
{
    unsigned long long sum = 0ULL;
    int whole = 1;
    for (unsigned int from = 0u; from < count; from += FLAC_BLOCK)
    {
        const unsigned int run = ((count - from) < FLAC_BLOCK) ? (count - from) : FLAC_BLOCK;
        const unsigned int frame = first + (from / FLAC_BLOCK);
        unsigned long long size = 0ULL;
        whole = whole &&
                (EMBED_CALL(formats_flac.frame, FlacCfg, .rate = SOUND_RATE, .samples = &s_samples[2u * from],
                            .count = run, .frame = frame, .cell = s_cell, .out = s_frame, .room = EMBED_SIZEOF(s_frame),
                            .size_out = &size) == FLAC_WRITTEN) &&
                frame_read(size, frame, from, run);
        sum += size;
    }
    check_that(whole, name);
    return sum;
}

static void sounds_checked(void)
{
    for (unsigned int sound = 0u; sound < (EMBED_SIZEOF(s_sounds) / EMBED_SIZEOF(s_sounds[0])); sound += 1u)
    {
        const Sound *const now = &s_sounds[sound];
        for (unsigned int at = 0u; at < (SOUND_SAMPLES * CHANNELS); at += 1u)
        {
            // each sound stays inside 16 bits
            s_samples[at] = (short)now->value(at / CHANNELS, at % CHANNELS);
        }
        const unsigned long long bytes = sound_checked(now->name, SOUND_SAMPLES, 0u);
        const unsigned long long part = (bytes * 100ULL) / ((unsigned long long)SOUND_SAMPLES * SAMPLE_BYTES);
        char text[128];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, "  ");
        mmgr_line_put(&line, now->name);
        mmgr_line_put(&line, ": bytes ");
        // both numbers are far inside an unsigned int
        mmgr_line_decimal(&line, (unsigned int)bytes, 1u);
        mmgr_line_put(&line, ", of 100 ");
        mmgr_line_decimal(&line, (unsigned int)part, 1u);
        mmgr_line_ch(&line, 10);
        platform_terminal_write(0, text, mmgr_line_finish(&line));
        check_that(part <= now->most, "the sound takes no more bytes than it should");
        // short frames, with counts that have few partitions or none
        static const unsigned int s_counts[] = {1u, 2u, 3u, 4u, 5u, 7u, 16u, 100u, 256u, 4095u};
        for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_counts) / EMBED_SIZEOF(s_counts[0])); at += 1u)
        {
            (void)sound_checked("a short frame has each sample", s_counts[at], 0u);
        }
    }
    // the first and the last number of each count of bytes
    static const unsigned int s_numbers[] = {0x7fu,     0x80u,     0x7ffu,     0x800u,     0xffffu,    0x10000u,
                                             0x1fffffu, 0x200000u, 0x3ffffffu, 0x4000000u, 0x7ffffffeu};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_numbers) / EMBED_SIZEOF(s_numbers[0])); at += 1u)
    {
        (void)sound_checked("a frame has its number", 64u, s_numbers[at]);
    }
}

static void setup_checked(void)
{
    unsigned char setup[FLAC_SETUP];
    unsigned long long size = 0ULL;
    const int put = EMBED_CALL(formats_flac.setup, FlacCfg, .rate = SOUND_RATE, .total = 0x123456789ULL, .out = setup,
                               .room = EMBED_SIZEOF(setup), .size_out = &size) == FLAC_WRITTEN;
    Bits bits = {.from = setup};
    check_that(put && (size == FLAC_SETUP) && (bits_read(&bits, 32u) == 0x80000022ULL),
               "the setup is the last block of metadata, of the kind 0 and of 34 bytes");
    check_that((bits_read(&bits, 32u) == 0x10001000ULL) && (bits_read(&bits, 48u) == 0ULL),
               "the setup has the samples of a frame");
    check_that((bits_read(&bits, 20u) == SOUND_RATE) && (bits_read(&bits, 3u) == 1ULL) &&
                   (bits_read(&bits, 5u) == 15ULL) && (bits_read(&bits, 36u) == 0x123456789ULL),
               "the setup has the rate, the channels, the depth and the count of the samples");
    check_that(EMBED_CALL(formats_flac.setup, FlacCfg, .rate = 0u, .total = 1ULL, .out = setup,
                          .room = EMBED_SIZEOF(setup), .size_out = &size) == FLAC_RANGE,
               "a rate of 0 is a refusal");
    check_that(EMBED_CALL(formats_flac.setup, FlacCfg, .rate = SOUND_RATE, .total = 1ULL, .out = setup,
                          .room = FLAC_SETUP - 1u, .size_out = &size) == FLAC_LARGE,
               "a short room is a refusal");
    check_that(EMBED_CALL(formats_flac.frame, FlacCfg, .rate = SOUND_RATE, .samples = s_samples,
                          .count = FLAC_BLOCK + 1u, .cell = s_cell, .out = s_frame, .room = EMBED_SIZEOF(s_frame),
                          .size_out = &size) == FLAC_RANGE,
               "a frame of too many samples is a refusal");
}

static unsigned int word_at(unsigned long long at)
{
    return (unsigned int)EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = &s_head[at], .width = MMGR_ENDIAN_32);
}

// The place of the box `name` between `from` and `end`, or 0. Each box there must end where the next one starts
static unsigned long long box_found(unsigned long long from, unsigned long long end, const char *name)
{
    unsigned long long found = 0ULL;
    unsigned long long at = from;
    while ((at + 8ULL) <= end)
    {
        const unsigned long long size = word_at(at);
        if ((size < 8ULL) || ((at + size) > end))
        {
            return 0ULL;
        }
        found = (EMBED_CALL(memor.cmp, MemoriaCfg, .src = &s_head[at + 4ULL], .other = name, .bytes = 4u) == 0) ? at
                                                                                                                : found;
        at += size;
    }
    return (at == end) ? found : 0ULL;
}

// the place of the box at the end of `path`, whose names go down from one box into the next
static unsigned long long box_at(unsigned long long from, unsigned long long end, const char *path)
{
    unsigned long long at = 0ULL;
    for (unsigned int name = 0u; path[name] != '\0'; name += 4u)
    {
        at = box_found(from, end, &path[name]);
        if (at == 0ULL)
        {
            return 0ULL;
        }
        from = at + 8ULL;
        end = at + word_at(at);
    }
    return at;
}

// the head of a file of three frames, with `packets` packets of sound
static void head_checked(unsigned int packets)
{
    static const unsigned int s_sizes[3] = {500u, 40u, 60u};
    static const unsigned int s_keys[2] = {0u, 2u};
    static const unsigned int s_lasts[3] = {1u, 1u, 90u};
    static const unsigned int s_packet_sizes[2] = {300u, 200u};
    static const unsigned char s_setup[17] = {0x81u, 1u, 2u, 3u};
    unsigned long long places[3];
    unsigned long long packet_places[2];
    unsigned long long size = 0ULL;
    Mp4Cfg head = {.width = 320u,
                   .height = 180u,
                   .rate = 30u,
                   .frames = 3u,
                   .sizes = s_sizes,
                   .places = places,
                   .lasts = s_lasts,
                   .keys = s_keys,
                   .keys_count = 2u,
                   .setup = s_setup,
                   .setup_bytes = EMBED_SIZEOF(s_setup),
                   .packets = packets,
                   .packet_sizes = s_packet_sizes,
                   .packet_places = packet_places,
                   .packet_samples = FLAC_BLOCK,
                   .samples = (packets == 0u) ? 0ULL : (((packets - 1ULL) * FLAC_BLOCK) + 704ULL),
                   .sound_rate = SOUND_RATE,
                   .channels = CHANNELS,
                   .sound_setup = s_frame,
                   .sound_setup_bytes = FLAC_SETUP,
                   .bytes = 1100ULL,
                   .out = s_head,
                   .room = EMBED_SIZEOF(s_head),
                   .size_out = &size};
    // the caller can leave more bytes than the head needs
    const unsigned long long before = formats_mp4.head_bytes(&head) + 50ULL;
    head.head = before;
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        places[at] = before + (at * 1000ULL);
    }
    packet_places[0] = before + 500ULL;
    packet_places[1] = before + 800ULL;
    check_that((formats_mp4.head(&head) == MP4_WRITTEN) && (size == before),
               "the head takes the bytes that the caller left for it");
    const unsigned long long data = size - 16ULL;
    check_that((word_at(data) == 1u) && (word_at(data + 12ULL) == 1116u), "the box of the data has all of it");
    const unsigned long long kind = box_found(0ULL, data, "ftyp");
    const unsigned long long movie = box_found(0ULL, data, "moov");
    check_that((kind == 0ULL) && (movie == 28ULL) && (word_at(20ULL) == 0x61763031u), "the file has the brand av01");
    const unsigned long long inside = movie + 8ULL;
    const unsigned long long first = box_found(inside, data, "mvhd");
    const unsigned long long track = first + word_at(first);
    const unsigned long long track_end = track + word_at(track);
    const unsigned long long table = box_at(track, track_end, "trakmdiaminfstbl");
    const unsigned long long table_end = table + word_at(table);
    check_that((first != 0ULL) && (table != 0ULL), "the boxes of the track fill each other");
    const unsigned long long image = box_found(table + 8ULL, table_end, "stsd") + 16ULL;
    check_that((word_at(image + 4ULL) == 0x61763031u) && (word_at(image + 32ULL) == ((320u << 16u) | 180u)) &&
                   (box_found(image + 86ULL, image + word_at(image), "av1C") == (image + 86ULL)) &&
                   (box_found(image + 86ULL, image + word_at(image), "colr") != 0ULL),
               "the image has its size, its setup and its colors");
    const unsigned long long lasts = box_found(table + 8ULL, table_end, "stts");
    check_that((word_at(lasts + 12ULL) == 2u) && (word_at(lasts + 16ULL) == 2u) && (word_at(lasts + 20ULL) == 1u) &&
                   (word_at(lasts + 24ULL) == 1u) && (word_at(lasts + 28ULL) == 90u) && (word_at(first + 24ULL) == 92u),
               "each frame lasts its units, and the movie all of them");
    const unsigned long long keys = box_found(table + 8ULL, table_end, "stss");
    check_that((word_at(keys + 12ULL) == 2u) && (word_at(keys + 16ULL) == 1u) && (word_at(keys + 20ULL) == 3u),
               "the key frames have their numbers from 1 on");
    const unsigned long long starts = box_found(table + 8ULL, table_end, "co64");
    check_that((word_at(starts + 12ULL) == 3u) && (word_at(starts + 28ULL) == (before + 1000ULL)),
               "each frame has its place");
    const unsigned long long sound = box_at(track_end, movie + word_at(movie), "trakmdiaminfstbl");
    check_that((sound != 0ULL) == (packets != 0u), "a file with sound has a track of it");
    if (packets != 0u)
    {
        const unsigned long long sound_end = sound + word_at(sound);
        const unsigned long long times = box_found(sound + 8ULL, sound_end, "stts");
        const unsigned long long form = box_found(sound + 8ULL, sound_end, "stsd") + 16ULL;
        check_that((word_at(times + 12ULL) == packets) && (word_at(times + (8ULL * packets) + 8ULL) == 1u) &&
                       (word_at(times + (8ULL * packets) + 12ULL) == 704u),
                   "the last packet lasts the samples that are left");
        check_that(box_found(form + 36ULL, form + word_at(form), "dfLa") == (form + 36ULL), "the sound has its setup");
    }
    head.room = before - 1ULL;
    check_that(formats_mp4.head(&head) == MP4_LARGE, "a short room for the head is a refusal");
    head.room = before;
    head.frames = 0u;
    check_that(formats_mp4.head(&head) == MP4_RANGE, "a file with no frame is a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    sounds_checked();
    setup_checked();
    head_checked(0u);
    head_checked(1u);
    head_checked(2u);
    return check_ended();
}

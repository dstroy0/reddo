// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// flac_read_test.c: the check of the read of FLAC. The three files of the appendix D of RFC 9639 give the samples that
// another decoder gives for them. Sounds that the writer of FLAC made come back sample for sample.
//
// A frame of 24 bits, put together here bit by bit, has what those files do not have. Its low bits are 0, and its
// linear predictor has a wide precision. It has wide codes of Rice, and partitions of plain numbers. Last, each file
// with one changed byte or with no end has a refusal or the right samples, and the read stays inside its room
#include "../../../../../../includes/reddo/audio/flac_read.h"
#include "../../../check/check.h"
#include "formats/flac/flac.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

#define ROUND_SAMPLES 9000u
#define BUILT_SAMPLES 64u
#define FILE_BYTES 65536u

static const embed_u8 s_one[] = {0x66u, 0x4cu, 0x61u, 0x43u, 0x80u, 0x00u, 0x00u, 0x22u, 0x10u, 0x00u, 0x10u, 0x00u,
                                 0x00u, 0x00u, 0x0fu, 0x00u, 0x00u, 0x0fu, 0x0au, 0xc4u, 0x42u, 0xf0u, 0x00u, 0x00u,
                                 0x00u, 0x01u, 0x3eu, 0x84u, 0xb4u, 0x18u, 0x07u, 0xdcu, 0x69u, 0x03u, 0x07u, 0x58u,
                                 0x6au, 0x3du, 0xadu, 0x1au, 0x2eu, 0x0fu, 0xffu, 0xf8u, 0x69u, 0x18u, 0x00u, 0x00u,
                                 0xbfu, 0x03u, 0x58u, 0xfdu, 0x03u, 0x12u, 0x8bu, 0xaau, 0x9au};
static const embed_i32 s_one_samples[] = {25588, 10416};
static const embed_u8 s_two[] = {
    0x66u, 0x4cu, 0x61u, 0x43u, 0x00u, 0x00u, 0x00u, 0x22u, 0x00u, 0x10u, 0x00u, 0x10u, 0x00u, 0x00u, 0x17u, 0x00u,
    0x00u, 0x44u, 0x0au, 0xc4u, 0x42u, 0xf0u, 0x00u, 0x00u, 0x00u, 0x13u, 0xd5u, 0xb0u, 0x56u, 0x49u, 0x75u, 0xe9u,
    0x8bu, 0x8du, 0x8bu, 0x93u, 0x04u, 0x22u, 0x75u, 0x7bu, 0x81u, 0x03u, 0x03u, 0x00u, 0x00u, 0x12u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x10u,
    0x04u, 0x00u, 0x00u, 0x3au, 0x20u, 0x00u, 0x00u, 0x00u, 0x72u, 0x65u, 0x66u, 0x65u, 0x72u, 0x65u, 0x6eu, 0x63u,
    0x65u, 0x20u, 0x6cu, 0x69u, 0x62u, 0x46u, 0x4cu, 0x41u, 0x43u, 0x20u, 0x31u, 0x2eu, 0x33u, 0x2eu, 0x33u, 0x20u,
    0x32u, 0x30u, 0x31u, 0x39u, 0x30u, 0x38u, 0x30u, 0x34u, 0x01u, 0x00u, 0x00u, 0x00u, 0x0eu, 0x00u, 0x00u, 0x00u,
    0x54u, 0x49u, 0x54u, 0x4cu, 0x45u, 0x3du, 0xd7u, 0xa9u, 0xd7u, 0x9cu, 0xd7u, 0x95u, 0xd7u, 0x9du, 0x81u, 0x00u,
    0x00u, 0x06u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0xffu, 0xf8u, 0x69u, 0x98u, 0x00u, 0x0fu, 0x99u, 0x12u,
    0x08u, 0x67u, 0x01u, 0x62u, 0x3du, 0x14u, 0x42u, 0x99u, 0x8fu, 0x5du, 0xf7u, 0x0du, 0x6fu, 0xe0u, 0x0cu, 0x17u,
    0xcau, 0xebu, 0x21u, 0x00u, 0x0eu, 0xe7u, 0xa7u, 0x7au, 0x24u, 0xa1u, 0x59u, 0x0cu, 0x12u, 0x17u, 0xb6u, 0x03u,
    0x09u, 0x7bu, 0x78u, 0x4fu, 0xaau, 0x9au, 0x33u, 0xd2u, 0x85u, 0xe0u, 0x70u, 0xadu, 0x5bu, 0x1bu, 0x48u, 0x51u,
    0xb4u, 0x01u, 0x0du, 0x99u, 0xd2u, 0xcdu, 0x1au, 0x68u, 0xf1u, 0xe6u, 0xb8u, 0x10u, 0xffu, 0xf8u, 0x69u, 0x18u,
    0x01u, 0x02u, 0xa4u, 0x02u, 0xc3u, 0x82u, 0xc4u, 0x0bu, 0xc1u, 0x4au, 0x03u, 0xeeu, 0x48u, 0xddu, 0x03u, 0xb6u,
    0x7cu, 0x13u, 0x30u};
static const embed_i32 s_two_samples[] = {10372,  6070,  18041,  10545, 14942,  8743,  17876,  10449, 15627,  9143,
                                          17899,  10463, 16242,  9502,  18077,  10569, 16824,  9840,  18263,  10680,
                                          17295,  10113, -14418, -8428, -15201, -8895, -14508, -8476, -15195, -8896,
                                          -14818, -8653, -15486, -9072, -15349, -8958, -16054, -9410};
static const embed_u8 s_three[] = {
    0x66u, 0x4cu, 0x61u, 0x43u, 0x80u, 0x00u, 0x00u, 0x22u, 0x10u, 0x00u, 0x10u, 0x00u, 0x00u, 0x00u, 0x1fu,
    0x00u, 0x00u, 0x1fu, 0x07u, 0xd0u, 0x00u, 0x70u, 0x00u, 0x00u, 0x00u, 0x18u, 0xf8u, 0xf9u, 0xe3u, 0x96u,
    0xf5u, 0xcbu, 0xcfu, 0xc6u, 0xdcu, 0x80u, 0x7fu, 0x99u, 0x77u, 0x90u, 0x6bu, 0x32u, 0xffu, 0xf8u, 0x68u,
    0x02u, 0x00u, 0x17u, 0xe9u, 0x44u, 0x00u, 0x4fu, 0x6fu, 0x31u, 0x3du, 0x10u, 0x47u, 0xd2u, 0x27u, 0xcbu,
    0x6du, 0x09u, 0x08u, 0x31u, 0x45u, 0x2bu, 0xdcu, 0x28u, 0x22u, 0x22u, 0x80u, 0x57u, 0xa3u};
static const embed_i32 s_three_samples[] = {0,  79,  111, 78,  8,   -61, -90, -68, -13, 42, 67, 53,
                                            13, -27, -46, -38, -12, 14,  24,  19,  6,   -4, -5, 0};

static EMBED_ALIGN(MMGR_CARCER_ALIGN) embed_u8 s_cell[FLAC_READ_CELL];
static EMBED_ALIGN(MMGR_ALIGN_BYTES) embed_u8 s_write_cell[FLAC_CELL];
static embed_u8 s_file[FILE_BYTES];
static embed_i32 s_read[(ROUND_SAMPLES + 1u) * 2u];
static short s_sound[ROUND_SAMPLES * 2u];

// the writer of the bits of a file at s_file
static embed_u32 s_bit;

static void put(embed_u32 value, embed_u32 count)
{
    for (embed_u32 at = count; at != 0u; at -= 1u)
    {
        const embed_u32 bit = (value >> (at - 1u)) & 1u;
        // a byte takes one bit of its own at a time
        s_file[s_bit / 8u] = (embed_u8)(s_file[s_bit / 8u] | (bit << (7u - (s_bit % 8u))));
        s_bit += 1u;
    }
}

// the sum of the bytes of s_file from `from` up to the place of the writer, a bit at a time
static embed_u32 sum_from(embed_u32 from)
{
    embed_u32 sum = 0u;
    for (embed_u32 bit = from * 8u; bit < s_bit; bit += 1u)
    {
        const embed_u32 in = (s_file[bit / 8u] >> (7u - (bit % 8u))) & 1u;
        const embed_u32 out = ((sum >> 15u) & 1u) ^ in;
        sum = ((sum << 1u) & 0xffffu) ^ ((out != 0u) ? 0x8005u : 0u);
    }
    return sum;
}

static int same(const embed_i32 *wanted, embed_u32 count)
{
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_read, .other = wanted,
                      .bytes = (embed_word)count * EMBED_SIZEOF(embed_i32)) == 0;
}

static void examples_checked(void)
{
    FlacSound sound;
    check_that((flac_counted(s_one, EMBED_SIZEOF(s_one), &sound) == FLAC_READ) && (sound.rate == 44100u) &&
                   (sound.channels == 2u) && (sound.depth == 16u) && (sound.count == 1u) &&
                   (flac_samples(s_one, EMBED_SIZEOF(s_one), s_read, s_cell) == FLAC_READ) && same(s_one_samples, 2u),
               "the first example of the standard");
    check_that((flac_counted(s_two, EMBED_SIZEOF(s_two), &sound) == FLAC_READ) && (sound.count == 19u) &&
                   (flac_samples(s_two, EMBED_SIZEOF(s_two), s_read, s_cell) == FLAC_READ) && same(s_two_samples, 38u),
               "the second example, with four blocks before its two frames");
    check_that((flac_counted(s_three, EMBED_SIZEOF(s_three), &sound) == FLAC_READ) && (sound.rate == 32000u) &&
                   (sound.channels == 1u) && (sound.depth == 8u) && (sound.count == 24u) &&
                   (flac_samples(s_three, EMBED_SIZEOF(s_three), s_read, s_cell) == FLAC_READ) &&
                   same(s_three_samples, 24u),
               "the third example, with a linear predictor");
}

// a number that looks like chance, from its place alone
static embed_u32 chance(embed_u32 at)
{
    embed_u32 value = (at * 2654435769u) + 12345u;
    value ^= value >> 15u;
    value *= 2246822519u;
    return value ^ (value >> 13u);
}

// The sound at s_sound as a file at s_file, by the writer of FLAC. The answer is its bytes
static embed_u32 file_written(void)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_file, .src = s_one, .bytes = 4u);
    unsigned long long size = 0ULL;
    int whole = EMBED_CALL(formats_flac.setup, FlacCfg, .rate = 48000u, .total = ROUND_SAMPLES, .out = s_file + 4,
                           .room = FLAC_SETUP, .size_out = &size) == FLAC_WRITTEN;
    unsigned long long at = 4ULL + size;
    for (embed_u32 from = 0u; from < ROUND_SAMPLES; from += FLAC_BLOCK)
    {
        const embed_u32 left = ROUND_SAMPLES - from;
        whole = whole && (EMBED_CALL(formats_flac.frame, FlacCfg, .rate = 48000u, .samples = &s_sound[from * 2u],
                                     .count = (left < FLAC_BLOCK) ? left : FLAC_BLOCK, .frame = from / FLAC_BLOCK,
                                     .cell = s_write_cell, .out = s_file + at, .room = FILE_BYTES - at,
                                     .size_out = &size) == FLAC_WRITTEN);
        at += size;
    }
    check_that(whole, "the writer of FLAC makes a file");
    // the file is inside FILE_BYTES
    return (embed_u32)at;
}

static void rounds_checked(void)
{
    for (embed_u32 kind = 0u; kind < 5u; kind += 1u)
    {
        embed_i32 left = 0;
        for (embed_u32 at = 0u; at < ROUND_SAMPLES; at += 1u)
        {
            // a slow walk, whose right channel is near the left one, or a click, or silence
            left += (embed_i32)(chance(at) % 201u) - 100;
            left = (left > 20000) ? 20000 : ((left < -20000) ? -20000 : left);
            const embed_i32 near = (embed_i32)(chance(at + 77u) % 9u) - 4;
            const embed_i32 walk = (kind == 4u) ? 0 : ((kind == 3u) ? (((at % 500u) == 0u) ? 32767 : 0) : left);
            // each value is inside 16 bits
            s_sound[at * 2u] = (short)((kind == 1u) ? (near * 3) : walk);
            s_sound[(at * 2u) + 1u] = (short)((kind == 2u) ? (near * 3) : (walk + ((kind < 3u) ? near : 0)));
        }
        const embed_u32 bytes = file_written();
        int right = flac_samples(s_file, bytes, s_read, s_cell) == FLAC_READ;
        for (embed_u32 at = 0u; at < (ROUND_SAMPLES * 2u); at += 1u)
        {
            right = right && (s_read[at] == s_sound[at]);
        }
        check_that(right, "a sound that the writer of FLAC made comes back sample for sample");
    }
}

// A file of one frame with 24 bits, whose low 3 bits are 0. Its samples go to s_built. The answer is its bytes
static embed_i32 s_built[BUILT_SAMPLES];

static embed_u32 file_built(void)
{
    static const embed_i32 s_factor[2] = {15000, -3000};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_file, .val = 0, .bytes = FILE_BYTES);
    s_bit = 0u;
    put(0x664c6143u, 32u);
    put(0x80000022u, 32u);
    put((BUILT_SAMPLES << 16u) | BUILT_SAMPLES, 32u);
    put(0u, 24u);
    put(0u, 24u);
    put(96000u, 20u);
    put(0u, 3u);
    put(23u, 5u);
    put(0u, 4u);
    put(BUILT_SAMPLES, 32u);
    s_bit += 128u;
    const embed_u32 from = s_bit / 8u;
    // the head: the count in 8 bits, the rate of 96 kHz in 16 bits, one channel, 24 bits, and a number of 3 bytes
    put(0xfff8u, 16u);
    put(0x6du, 8u);
    put(0x0cu, 8u);
    put(0xe18080u, 24u);
    put(BUILT_SAMPLES - 1u, 8u);
    put(96000u & 0xffffu, 16u);
    put(0u, 8u);
    // a linear predictor of the order 2, 3 low bits of 0, a precision of 15 bits and a shift of 14
    put(33u, 7u);
    put(1u, 1u);
    put(1u, 3u);
    embed_i32 value[BUILT_SAMPLES] = {-1000000, 1048575};
    put((embed_u32)value[0] & 0x1fffffu, 21u);
    put((embed_u32)value[1] & 0x1fffffu, 21u);
    put(14u, 4u);
    put(14u, 5u);
    put((embed_u32)s_factor[0] & 0x7fffu, 15u);
    put((embed_u32)s_factor[1] & 0x7fffu, 15u);
    // codes of Rice with a parameter of 5 bits, in 4 partitions
    put(1u, 2u);
    put(2u, 4u);
    for (embed_u32 at = 2u; at < BUILT_SAMPLES; at += 1u)
    {
        const embed_u32 part = at / 16u;
        // the partition 2 has no rest, and the last one has small numbers, one of them with a long code
        const embed_i32 wide = (embed_i32)(chance(at) % 200001u) - 100000;
        const embed_i32 rest =
            (part == 2u) ? 0 : ((part == 3u) ? ((at == 50u) ? -90 : (embed_i32)(at % 3u) - 1) : wide);
        if ((at == 2u) || ((at % 16u) == 0u))
        {
            static const embed_u32 s_heads[4][2] = {{16u, 5u}, {(31u << 5u) | 18u, 10u}, {31u << 5u, 10u}, {0u, 5u}};
            put(s_heads[part][0], s_heads[part][1]);
        }
        const embed_u32 folded = (rest < 0) ? (((embed_u32)(-rest) * 2u) - 1u) : ((embed_u32)rest * 2u);
        const embed_u32 rice = (part == 0u) ? 16u : 0u;
        if (part == 1u)
        {
            put((embed_u32)rest & 0x3ffffu, 18u);
        }
        else if (part != 2u)
        {
            // more than 57 bits of 0 for the long code
            s_bit += folded >> rice;
            put(1u, 1u);
            put(folded & ((1u << rice) - 1u), rice);
        }
        const embed_i64 sum = ((embed_i64)s_factor[0] * value[at - 1u]) + ((embed_i64)s_factor[1] * value[at - 2u]);
        // a guess is below its two samples
        value[at] = rest + (embed_i32)(sum >> 14);
    }
    s_bit = (s_bit + 7u) & ~7u;
    put(sum_from(from), 16u);
    for (embed_u32 at = 0u; at < BUILT_SAMPLES; at += 1u)
    {
        s_built[at] = value[at] * 8;
    }
    return s_bit / 8u;
}

static void damage_checked(embed_u32 bytes, embed_u32 samples)
{
    static embed_u8 s_whole[FILE_BYTES];
    static embed_i32 s_right[(ROUND_SAMPLES + 1u) * 2u];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_whole, .src = s_file, .bytes = bytes);
    int right = flac_samples(s_file, bytes, s_read, s_cell) == FLAC_READ;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_right, .src = s_read, .bytes = EMBED_SIZEOF(s_read));
    embed_u32 refused = 0u;
    for (embed_u32 at = 0u; at < (bytes * 3u); at += 1u)
    {
        const embed_u32 place = at / 3u;
        s_file[place] = (embed_u8)(s_whole[place] ^ (1u + (chance(at) % 255u)));
        FlacSound sound;
        const int counted =
            (flac_counted(s_file, bytes, &sound) == FLAC_READ) && (sound.count <= samples) && (sound.channels <= 2u);
        const int read = counted && (flac_samples(s_file, bytes, s_read, s_cell) == FLAC_READ);
        // the digest of the stream, its sizes and its rate are no part of a frame
        right = right && (!read || (place < 42u) ||
                          (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_read, .other = s_right,
                                      .bytes = (embed_word)samples * EMBED_SIZEOF(embed_i32)) == 0));
        refused += read ? 0u : 1u;
        s_file[place] = s_whole[place];
    }
    check_that(right && (refused > bytes), "a changed byte in a frame has a refusal");
    right = 1;
    for (embed_u32 at = 0u; at < bytes; at += 1u)
    {
        right = right && (flac_samples(s_file, at, s_read, s_cell) != FLAC_READ);
    }
    check_that(right, "a file with no end has a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    examples_checked();
    rounds_checked();
    const embed_u32 bytes = file_built();
    FlacSound sound;
    check_that((flac_counted(s_file, bytes, &sound) == FLAC_READ) && (sound.rate == 96000u) && (sound.depth == 24u) &&
                   (flac_samples(s_file, bytes, s_read, s_cell) == FLAC_READ) && same(s_built, BUILT_SAMPLES),
               "a frame of 24 bits with each part that the examples do not have");
    damage_checked(bytes, BUILT_SAMPLES);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_file, .src = s_two, .bytes = EMBED_SIZEOF(s_two));
    damage_checked(EMBED_SIZEOF(s_two), 38u);
    check_that(flac_counted(s_two, 3ULL, &sound) == FLAC_READ_NOT, "a text of 3 bytes is no FLAC file");
    return check_ended();
}

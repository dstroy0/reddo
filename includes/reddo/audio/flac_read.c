// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// flac_read.c: the read of a FLAC file (flac_read.h). After its blocks of metadata a file has frames, and a frame has a
// subframe for each channel. A subframe guesses each sample from the ones before it, and has the rest in Rice codes.
//
// The bits come from windows of 64 bits. The sum at the end of a frame covers its head too, and thus the read does not
// use the sum of the head. No value of a frame leaves the bounds of the work before that sum says that it is right
#include "flac_read.h"

#include "clz/clz.h"
#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"

// The word at the start of a file and its bytes. Then the bytes of the head of a block, and of the block of the stream
#define FLAC_WORD 0x664c6143u
#define FLAC_WORD_BYTES 4u
#define BLOCK_HEAD 4u
#define STREAM_BYTES 34u

// the first 15 bits of a frame, and the most samples that it has in a channel
#define FRAME_SYNC 0x7ffcu
#define FRAME_SAMPLES 65535u
#define FRAME_SUM_BYTES 2u

// the codes of the two channels as one of them and their difference, or their mean and their difference
#define PAIR_LEFT_SIDE 8u
#define PAIR_SIDE_RIGHT 9u
#define PAIR_MIDDLE_SIDE 10u

// the kinds of a subframe. The order of a predictor adds to the last two
#define KIND_CONSTANT 0u
#define KIND_VERBATIM 1u
#define KIND_FIXED 8u
#define KIND_LINEAR 32u
#define FIXED_ORDERS 4u
#define LINEAR_ORDERS 32u

// the bits of a window that are there at each place of the text
#define WINDOW_BITS 57u
#define SUM_TABLES 8u

// the bits of a text, from the place `at` on. A place past the end has bits of 0
typedef struct
{
    const embed_u8 *text;
    embed_u64 length;
    embed_u64 at;
} FlacLine;

// The work of a read. It has the samples of each channel of a frame, and the tables of the sum of a frame. There is a
// table for each byte of a word
typedef struct
{
    embed_i32 lane[FLAC_READ_CHANNELS][FRAME_SAMPLES + 1u];
    embed_u16 sum[SUM_TABLES][256];
} FlacWork;
_Static_assert(EMBED_SIZEOF(FlacWork) <= FLAC_READ_CELL, "the cell of a caller has the work of a read");

// the head of a frame: its samples in each channel, its channels, the code of its pair, and the bits of a sample
typedef struct
{
    embed_u32 count;
    embed_u32 channels;
    embed_u32 pair;
    embed_u32 depth;
} FlacHead;

// the 8 bytes from the byte `byte` on, the first one highest, with 0 for each byte past the end
static embed_u64 word_at(const FlacLine *line, embed_u64 byte)
{
    if ((byte + 8ULL) <= line->length)
    {
        return EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = line->text + byte, .width = MMGR_ENDIAN_64);
    }
    embed_u64 word = 0ULL;
    const embed_u64 left = (byte < line->length) ? (line->length - byte) : 0ULL;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &word, .src = line->text + (line->length - left), .bytes = left);
    return EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = (const embed_u8 *)&word, .width = MMGR_ENDIAN_64);
}

// the bits from the place of `line` on, the first one highest. At least WINDOW_BITS of them are there
static embed_u64 window(const FlacLine *line)
{
    return word_at(line, line->at >> 3u) << (line->at & 7ULL);
}

// the next `count` bits of `line` as a number, 32 at most
static embed_u32 taken(FlacLine *line, embed_u32 count)
{
    // the shift by 1 and then by the rest keeps a count of 0 inside the width of the word
    const embed_u64 bits = (window(line) >> 1u) >> (63u - count);
    line->at += count;
    // the number has 32 bits at most
    return (embed_u32)bits;
}

// the next `count` bits of `line` as a number with a sign, 32 at most
static embed_i32 taken_signed(FlacLine *line, embed_u32 count)
{
    const embed_u32 bits = taken(line, count);
    // the bits go to the top of the word, and the shift back copies the sign
    return (count == 0u) ? 0 : ((embed_i32)(bits << (32u - count)) >> (32u - count));
}

// the count of the bits of 0 before the next bit of 1, which it takes too
static embed_u32 zeros_taken(FlacLine *line)
{
    embed_u32 zeros = 0u;
    embed_u64 bits = window(line) >> (64u - WINDOW_BITS);
    while ((bits == 0ULL) && ((line->at >> 3u) < line->length))
    {
        zeros += WINDOW_BITS;
        line->at += WINDOW_BITS;
        bits = window(line) >> (64u - WINDOW_BITS);
    }
    // the low bit keeps the count inside the window where the text ends
    const embed_u32 lead = (embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = (bits << (64u - WINDOW_BITS)) | 1ULL);
    line->at += lead + 1u;
    return zeros + lead;
}

// The block of the stream of the `length` bytes at `text` into `sound`, and the place of the first frame into `from`
static embed_u32 head_read(const embed_u8 *text, embed_u64 length, FlacSound *sound, embed_u64 *from)
{
    FlacLine line = {.text = text, .length = length};
    if ((length < (FLAC_WORD_BYTES + BLOCK_HEAD + STREAM_BYTES)) || (taken(&line, 32u) != FLAC_WORD))
    {
        return FLAC_READ_NOT;
    }
    embed_u32 last = taken(&line, 1u);
    const embed_u32 kind = taken(&line, 7u);
    embed_u64 bytes = taken(&line, 24u);
    if ((kind != 0u) || (bytes != STREAM_BYTES))
    {
        return FLAC_READ_NOT;
    }
    // the samples and the bytes of a frame, which each frame says for itself
    line.at += 80u;
    sound->rate = taken(&line, 20u);
    sound->channels = taken(&line, 3u) + 1u;
    sound->depth = taken(&line, 5u) + 1u;
    const embed_u32 above = taken(&line, 4u);
    sound->count = taken(&line, 32u);
    embed_u64 at = FLAC_WORD_BYTES + BLOCK_HEAD + STREAM_BYTES;
    while ((last == 0u) && ((at + BLOCK_HEAD) <= length))
    {
        line.at = at * 8ULL;
        last = taken(&line, 1u);
        (void)taken(&line, 7u);
        bytes = taken(&line, 24u);
        at += BLOCK_HEAD + bytes;
    }
    if ((last == 0u) || (at > length))
    {
        return FLAC_READ_DAMAGED;
    }
    *from = at;
    const int fits = (sound->rate != 0u) && (sound->channels <= FLAC_READ_CHANNELS) &&
                     (sound->depth <= FLAC_READ_DEPTH) && (above == 0u) && (sound->count != 0u);
    return fits ? FLAC_READ : FLAC_READ_FORMAT;
}

embed_u32 flac_counted(const embed_u8 *text, embed_u64 length, FlacSound *sound)
{
    embed_u64 from = 0ULL;
    *sound = (FlacSound){0};
    return head_read(text, length, sound, &from);
}

// The tables of the sum with x^16 + x^15 + x^2 + 1. The table `table` has the sum of a byte with that many bytes of 0
// after it
static void sums_made(FlacWork *work)
{
    for (embed_u32 byte = 0u; byte < 256u; byte += 1u)
    {
        embed_u32 sum = byte << 8u;
        for (embed_u32 table = 0u; table < SUM_TABLES; table += 1u)
        {
            for (embed_u32 bit = 0u; bit < 8u; bit += 1u)
            {
                sum = ((sum << 1u) ^ (((sum & 0x8000u) != 0u) ? 0x8005u : 0u)) & 0xffffu;
            }
            // the mask keeps 16 bits
            work->sum[table][byte] = (embed_u16)sum;
        }
    }
}

// the sum of the bytes of `line` from `from` up to `to`, 8 bytes at a time
static embed_u32 sum_of(const FlacWork *work, const FlacLine *line, embed_u64 from, embed_u64 to)
{
    embed_u32 sum = 0u;
    embed_u64 at = from;
    // a short word goes first, with bytes of 0 before it. They do not change a sum of 0
    const embed_u64 first = (to - from) & 7ULL;
    for (embed_u64 bytes = (first != 0ULL) ? first : 8ULL; at < to; bytes = 8ULL)
    {
        const embed_u64 word = (word_at(line, at) >> (64ULL - (bytes * 8ULL))) ^ ((embed_u64)sum << 48u);
        // each index is one byte of the word
        sum = work->sum[7][word >> 56u] ^ work->sum[6][(word >> 48u) & 255ULL] ^ work->sum[5][(word >> 40u) & 255ULL] ^
              work->sum[4][(word >> 32u) & 255ULL] ^ work->sum[3][(word >> 24u) & 255ULL] ^
              work->sum[2][(word >> 16u) & 255ULL] ^ work->sum[1][(word >> 8u) & 255ULL] ^ work->sum[0][word & 255ULL];
        at += bytes;
    }
    return sum;
}

// The head of the frame at `line` into `head`. The answer is 0 for bits that no frame has, or for a frame that is not
// of `sound`
static int frame_headed(FlacLine *line, const FlacSound *sound, FlacHead *head)
{
    static const embed_u8 s_depths[8] = {0u, 8u, 12u, 0u, 16u, 20u, 24u, 32u};
    const int synced = taken(line, 15u) == FRAME_SYNC;
    (void)taken(line, 1u);
    const embed_u32 size = taken(line, 4u);
    const embed_u32 rate = taken(line, 4u);
    head->pair = taken(line, 4u);
    const embed_u32 depth = taken(line, 3u);
    const embed_u32 spare = taken(line, 1u);
    // the first byte of the number has a bit of 1 for each byte, and none for a number of one byte
    const embed_u32 ones = (embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = ~window(line) | 1ULL);
    line->at += ((ones == 0u) ? 1u : ones) * 8u;
    if (size == 1u)
    {
        head->count = 192u;
    }
    else if (size < 6u)
    {
        head->count = 144u << size;
    }
    else
    {
        head->count = (size >= 8u) ? (1u << size) : (taken(line, (size == 6u) ? 8u : 16u) + 1u);
    }
    line->at += (rate == 12u) ? 8u : (((rate == 13u) || (rate == 14u)) ? 16u : 0u);
    // the sum of the head
    line->at += 8u;
    head->channels = (head->pair < PAIR_LEFT_SIDE) ? (head->pair + 1u) : 2u;
    head->depth = (depth == 0u) ? sound->depth : s_depths[depth];
    return synced && (size != 0u) && (rate != 15u) && (head->pair <= PAIR_MIDDLE_SIDE) && (spare == 0u) &&
           (ones != 1u) && (ones < 8u) && (head->count <= FRAME_SAMPLES) && (head->channels <= FLAC_READ_CHANNELS) &&
           (head->channels == sound->channels) && (head->depth == sound->depth);
}

// The rest of each sample of `lane` from `order` up to `count`. A partition has codes of Rice, or plain numbers. The
// answer is 0 for partitions that the count does not have
static int rest_read(FlacLine *line, embed_i32 *lane, embed_u32 count, embed_u32 order)
{
    const embed_u32 method = taken(line, 2u);
    const embed_u32 power = taken(line, 4u);
    const embed_u32 size = count >> power;
    if ((method > 1u) || ((size << power) != count) || (size < order) || (size == 0u))
    {
        return 0;
    }
    const embed_u32 width = 4u + method;
    embed_u32 at = order;
    for (embed_u32 end = size; end <= count; end += size)
    {
        const embed_u32 rice = taken(line, width);
        if (rice == ((1u << width) - 1u))
        {
            const embed_u32 plain = taken(line, 5u);
            for (; at < end; at += 1u)
            {
                lane[at] = taken_signed(line, plain);
            }
        }
        for (; at < end; at += 1u)
        {
            const embed_u32 high = zeros_taken(line);
            const embed_u32 folded = (high << rice) | taken(line, rice);
            // the low bit is the sign, and the number is its half
            lane[at] = (embed_i32)((folded >> 1u) ^ (0u - (folded & 1u)));
        }
        if ((line->at >> 3u) > line->length)
        {
            return 0;
        }
    }
    return 1;
}

// each sample of `lane` from `order` up to `count`, whose rest is there, with the guess of the predictor on it
static void guessed(embed_i32 *lane, embed_u32 count, const embed_i32 *factor, embed_u32 order, embed_u32 shift)
{
    for (embed_u32 at = order; at < count; at += 1u)
    {
        embed_i64 sum = 0;
        for (embed_u32 back = 0u; back < order; back += 1u)
        {
            sum += (embed_i64)factor[back] * lane[at - 1u - back];
        }
        // a sample of a whole file has 25 bits at most, and the sum of the frame finds one that does not
        lane[at] = (embed_i32)(lane[at] + (sum >> shift));
    }
}

// The subframe at `line` into the `count` samples of `lane`, whose samples have `depth` bits. The answer is 0 for bits
// that no subframe has
static int subframe_read(FlacLine *line, embed_i32 *lane, embed_u32 count, embed_u32 depth)
{
    static const embed_i32 s_fixed[FIXED_ORDERS + 1u][FIXED_ORDERS] = {
        {0, 0, 0, 0}, {1, 0, 0, 0}, {2, -1, 0, 0}, {3, -3, 1, 0}, {4, -6, 4, -1}};
    const embed_u32 above = taken(line, 1u);
    const embed_u32 kind = taken(line, 6u);
    const embed_u32 wasted = (taken(line, 1u) != 0u) ? (zeros_taken(line) + 1u) : 0u;
    if ((above != 0u) || (wasted >= depth))
    {
        return 0;
    }
    const embed_u32 bits = depth - wasted;
    const int linear = kind >= KIND_LINEAR;
    const int fixed = (kind >= KIND_FIXED) && (kind <= (KIND_FIXED + FIXED_ORDERS));
    if (!linear && !fixed && (kind > KIND_VERBATIM))
    {
        return 0;
    }
    const embed_u32 order = linear ? (kind - KIND_LINEAR + 1u) : (fixed ? (kind - KIND_FIXED) : 0u);
    const embed_u32 plain = (kind == KIND_VERBATIM) ? count : ((kind == KIND_CONSTANT) ? 1u : order);
    if (plain > count)
    {
        return 0;
    }
    for (embed_u32 at = 0u; at < plain; at += 1u)
    {
        lane[at] = taken_signed(line, bits);
    }
    for (embed_u32 at = 1u; (kind == KIND_CONSTANT) && (at < count); at += 1u)
    {
        lane[at] = lane[0];
    }
    if (linear || fixed)
    {
        embed_i32 factor[LINEAR_ORDERS] = {0};
        embed_u32 shift = 0u;
        if (linear)
        {
            const embed_u32 precision = taken(line, 4u) + 1u;
            shift = taken(line, 5u);
            // a shift with a sign is a refusal, and so is the precision of 16 bits
            if ((precision == 16u) || (shift >= 16u))
            {
                return 0;
            }
            for (embed_u32 at = 0u; at < order; at += 1u)
            {
                factor[at] = taken_signed(line, precision);
            }
        }
        if (!rest_read(line, lane, count, order))
        {
            return 0;
        }
        guessed(lane, count, linear ? factor : s_fixed[order], order, shift);
    }
    for (embed_u32 at = 0u; (wasted != 0u) && (at < count); at += 1u)
    {
        // the shift goes over the bits with no sign, and it wraps for no sample of a whole file
        lane[at] = (embed_i32)((embed_u32)lane[at] << wasted);
    }
    return 1;
}

// the two channels of `head` from the pair that the frame has, side by side into `samples`
static void pair_put(const FlacWork *work, const FlacHead *head, embed_i32 *samples)
{
    for (embed_u32 at = 0u; at < head->count; at += 1u)
    {
        const embed_i64 first = work->lane[0][at];
        const embed_i64 second = work->lane[1][at];
        // the mean lost its low bit, which the difference has too
        const embed_i64 middle = (first * 2) + (second & 1);
        embed_i64 left = first;
        embed_i64 right = second;
        if (head->pair == PAIR_LEFT_SIDE)
        {
            right = first - second;
        }
        else if (head->pair == PAIR_SIDE_RIGHT)
        {
            left = first + second;
        }
        else if (head->pair == PAIR_MIDDLE_SIDE)
        {
            left = (middle + second) >> 1;
            right = (middle - second) >> 1;
        }
        // both have 24 bits in a whole file
        samples[at * 2u] = (embed_i32)left;
        samples[(at * 2u) + 1u] = (embed_i32)right;
    }
}

// The frame at `line` into `samples`, with room for `room` samples of each channel. The answer is the count of them, 0
// for a frame with damage
static embed_u32 frame_read(FlacLine *line, const FlacSound *sound, FlacWork *work, embed_i32 *samples, embed_u32 room)
{
    const embed_u64 from = line->at >> 3u;
    FlacHead head = {0};
    if (!frame_headed(line, sound, &head) || (head.count > room))
    {
        return 0u;
    }
    for (embed_u32 channel = 0u; channel < head.channels; channel += 1u)
    {
        // the difference of two samples has a bit more than they have
        const int apart = (channel == 0u) ? (head.pair == PAIR_SIDE_RIGHT)
                                          : ((head.pair == PAIR_LEFT_SIDE) || (head.pair == PAIR_MIDDLE_SIDE));
        if (!subframe_read(line, work->lane[channel], head.count, head.depth + (apart ? 1u : 0u)))
        {
            return 0u;
        }
    }
    const embed_u64 to = (line->at + 7ULL) >> 3u;
    line->at = to * 8ULL;
    if (((to + FRAME_SUM_BYTES) > line->length) || (sum_of(work, line, from, to) != taken(line, 16u)))
    {
        return 0u;
    }
    if (head.channels == 2u)
    {
        pair_put(work, &head, samples);
    }
    else
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = samples, .src = work->lane[0],
                   .bytes = (embed_word)head.count * EMBED_SIZEOF(embed_i32));
    }
    return head.count;
}

embed_u32 flac_samples(const embed_u8 *text, embed_u64 length, embed_i32 *samples, void *cell)
{
    FlacWork *const work = (FlacWork *)cell;
    FlacSound sound = {0};
    embed_u64 from = 0ULL;
    const embed_u32 answer = head_read(text, length, &sound, &from);
    if (answer != FLAC_READ)
    {
        return answer;
    }
    sums_made(work);
    FlacLine line = {.text = text, .length = length, .at = from * 8ULL};
    embed_u32 at = 0u;
    while (at < sound.count)
    {
        const embed_u32 count =
            frame_read(&line, &sound, work, samples + ((embed_word)at * sound.channels), sound.count - at);
        if (count == 0u)
        {
            return FLAC_READ_DAMAGED;
        }
        at += count;
    }
    return FLAC_READ;
}

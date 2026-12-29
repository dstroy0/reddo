// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// lz4_test.c: the check of the LZ4 block codec. Inputs of each kind pack and unpack to the same bytes. They
// are no byte, each small size, one byte again and again, short patterns, noise, a picture, and a text. The block and
// the bytes of each input go to files, and `harness.py reddo2d lz4` reads the blocks with the library of LZ4.
//
// A block cut short, one with other bytes, and a room that is too small each give an error or some bytes inside the
// room. The bytes after the room stay as they were
#include "../../../check/check.h"
#include "codecs/lz4/lz4_block.h"
#include "formats/png/png.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define CHECK_BYTES (1u << 20u)
#define CHECK_ROOM (CHECK_BYTES + (CHECK_BYTES / 128u) + 64u)
// the bytes after a room that must stay, and their value
#define CHECK_GUARD 64u
#define CHECK_GUARD_BYTE 0xa5u
#define CHECK_DAMAGES 4000u
// the picture and the text that the check packs, from the folder of the check
#define CHECK_PICTURE "/../../../docs/images/color_pane.png"
#define CHECK_TEXT "/../../../includes/reddo/reddo2d/play.c"

static char s_root[PATH_MAX_LEN];
static unsigned char s_in[CHECK_BYTES];
static unsigned char s_block[CHECK_ROOM];
static unsigned char s_out[CHECK_BYTES + CHECK_GUARD];
static unsigned int s_random = 1u;

static unsigned int random_next(void)
{
    // the low bits of the state have short periods, and thus the answer takes the high ones
    s_random = (s_random * 1664525u) + 1013904223u;
    return s_random >> 8u;
}

static void file_put(const char *name, const char *end, const unsigned char *bytes, unsigned long long size)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, 0x2f);
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, end);
    (void)mmgr_line_finish(&line);
    check_that(platform_file_written(path, bytes, size), name);
}

// The file `relative` from the folder of the check read into the input. The answer is its bytes, CHECK_BYTES at most,
// or 0
static unsigned int file_read(const char *relative)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
    unsigned long long size = 0ULL;
    // the file is CHECK_BYTES at most
    return platform_file_read(path, s_in, CHECK_BYTES, &size) ? (unsigned int)size : 0u;
}

// the bytes after the room `room` of the output are as they were
static int guarded(unsigned long long room)
{
    return memor.run(&(MemoriaCfg){.src = s_out + room, .bytes = CHECK_GUARD, .val = CHECK_GUARD_BYTE}) == CHECK_GUARD;
}

// the block of `size` bytes unpacked into a room of `room` bytes. The answer is that of the call
static long long unpacked(unsigned long long size, unsigned long long room)
{
    memor.set(&(MemoriaCfg){.dst = s_out + room, .val = CHECK_GUARD_BYTE, .bytes = CHECK_GUARD});
    return lz4_decode(&(EngineBytesRequest){.in = s_block, .in_bytes = size, .out = s_out, .out_capacity = room});
}

// The first `size` bytes of the input packed, then unpacked to the same bytes. A name that is not empty puts the two in
// files. The answer is the bytes of the block
static unsigned long long packed(const char *name, unsigned int size)
{
    const unsigned long long bound = lz4_bound(size);
    const long long bytes =
        lz4_encode(&(EngineBytesRequest){.in = s_in, .in_bytes = size, .out = s_block, .out_capacity = bound});
    check_that((bytes > 0LL) && ((unsigned long long)bytes <= bound), "an input packs inside its bound");
    // the count is above 0, as checked
    const unsigned long long block = (unsigned long long)bytes;
    check_that(unpacked(block, size) == (long long)size, "a block unpacks to the count of its bytes");
    check_that(memor.cmp(&(MemoriaCfg){.src = s_in, .other = s_out, .bytes = size}) == 0,
               "a block unpacks to its bytes");
    check_that(guarded(size), "an unpack writes no byte past its room");
    check_that((size == 0u) || (unpacked(block, size - 1u) == ENGINE_BYTES_ERROR), "a room too small is an error");
    check_that(guarded((size == 0u) ? 0u : (size - 1u)), "a room too small keeps the bytes past it");
    check_that(lz4_encode(&(EngineBytesRequest){
                   .in = s_in, .in_bytes = size, .out = s_out, .out_capacity = block - 1ULL}) == ENGINE_BYTES_ERROR,
               "a block past its room is an error");
    if (name[0] != 0)
    {
        file_put(name, ".raw", s_in, size);
        file_put(name, ".lz4", s_block, block);
    }
    return block;
}

// the block of the last pack with some bytes changed or its end cut off, unpacked many times
static void damaged(unsigned long long block, unsigned int size)
{
    int inside = 1;
    for (unsigned int turn = 0u; turn < CHECK_DAMAGES; turn += 1u)
    {
        const unsigned int at = random_next() % (unsigned int)block;
        const unsigned char was = s_block[at];
        // a byte of a random number
        s_block[at] = (unsigned char)random_next();
        const unsigned long long cut = ((turn % 4u) == 0u) ? (random_next() % block) : block;
        const long long got = unpacked(cut, size);
        inside = inside && guarded(size) && (got >= ENGINE_BYTES_ERROR) && (got <= (long long)size);
        s_block[at] = was;
    }
    check_that(inside, "a damaged block stays inside its rooms");
}

static void patterns_checked(void)
{
    static const unsigned int s_periods[] = {1u, 2u, 3u, 4u, 5u, 7u, 8u, 12u, 15u, 16u, 17u, 31u, 33u, 64u, 100u};
    for (unsigned int size = 0u; size < 300u; size += 1u)
    {
        for (unsigned int at = 0u; at < size; at += 1u)
        {
            // four values alone, and thus each small size has some matches
            s_in[at] = (unsigned char)(random_next() % 4u);
        }
        (void)packed("", size);
    }
    for (unsigned int turn = 0u; turn < (EMBED_SIZEOF(s_periods) / EMBED_SIZEOF(s_periods[0])); turn += 1u)
    {
        const unsigned int period = s_periods[turn];
        for (unsigned int at = 0u; at < 5000u; at += 1u)
        {
            // a byte of a random number
            s_in[at] = (at < period) ? (unsigned char)random_next() : s_in[at - period];
        }
        check_that(packed("", 5000u) < (period + 64u), "a short pattern takes few bytes");
        (void)packed("", 4096u + period);
    }
}

static void kinds_checked(void)
{
    memor.set(&(MemoriaCfg){.dst = s_in, .val = 7u, .bytes = CHECK_BYTES});
    check_that(packed("one", CHECK_BYTES) < (CHECK_BYTES / 200u), "one byte again and again packs near the most");
    for (unsigned int at = 0u; at < CHECK_BYTES; at += 1u)
    {
        // a byte of a random number
        s_in[at] = (unsigned char)random_next();
    }
    check_that(packed("noise", CHECK_BYTES) <= lz4_bound(CHECK_BYTES), "noise stays inside its bound");
    // the second half is the first one, too far back, and then near the most that an offset goes
    memor.cpy(&(MemoriaCfg){.dst = s_in + 65535u, .src = s_in, .bytes = 65535u});
    check_that(packed("far", 131070u) < 67000u, "a match goes back 65535 bytes");
    memor.cpy(&(MemoriaCfg){.dst = s_in + 65536u, .src = s_in, .bytes = 65535u});
    (void)packed("farther", 131071u);
    const unsigned int picture = file_read(CHECK_PICTURE);
    check_that(picture > 1000u, "the picture reads");
    (void)packed("png", picture);
    const unsigned int size = file_read(CHECK_TEXT);
    check_that(size > 1000u, "the text reads");
    const unsigned long long block = packed("text", size);
    check_that((block * 10ULL) < ((unsigned long long)size * 4ULL), "a text packs to less than 4 parts of 10");
    damaged(block, size);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("lz4", s_root);
    patterns_checked();
    kinds_checked();
    check_that(lz4_encode(&(EngineBytesRequest){
                   .in = s_in, .in_bytes = LZ4_INPUT_CEILING + 1ULL, .out = s_block, .out_capacity = CHECK_ROOM}) ==
                   ENGINE_BYTES_ERROR,
               "an input past the ceiling is an error");
    check_that(unpacked(0ULL, 16ULL) == ENGINE_BYTES_ERROR, "a block of no bytes is an error");
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// image_keyed.c: the read of an image whose first color is clear (image_keyed.h). A PNG goes through the reader of PNG
// files, with a chunk `tRNS` put in that makes the index 0 clear. This file reads the other two forms
#include "image_keyed.h"
#include "codecs/inflate/inflate.h"
#include "formats/png/png.h"
#include "game_files.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "png_write.h"
#include "reddo2d.h"

// the bytes of a file at most
#define KEYED_FILE (1ULL << 28u)
// The signature of a PNG, the bytes of a chunk round its data, and the places of the width and the height
#define KEYED_PNG 8u
#define KEYED_CHUNK 12u
#define KEYED_WIDTH 16u
#define KEYED_HEIGHT 20u
// The head of an XYZ, and the bytes of its colors
#define KEYED_XYZ 8u
#define KEYED_COLORS 768u
// The head of a BMP file, the place of its pixels in it, and the sizes of the two heads that can follow
#define KEYED_BMP 14u
#define KEYED_BMP_PIXELS 10u
#define KEYED_BMP_CORE 12u
#define KEYED_BMP_INFO 40u

// a chunk `tRNS` with one byte, the alpha 0 of the index 0, and its CRC
static const unsigned char s_clear[] = {0u, 0u, 0u, 1u, 't', 'R', 'N', 'S', 0u, 0x40u, 0xe6u, 0xd8u, 0x66u};

typedef struct
{
    const Reddo2dImageKeyedCfg *args;
    const unsigned char *bytes;
    unsigned int size;
} KeyedFile;

static int keyed_is(const KeyedFile *file, unsigned int at, const char *name, unsigned int length)
{
    return ((at + length) <= file->size) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file->bytes + at, .other = name, .bytes = length) == 0);
}

// the 4 bytes at `at` as a number, the most significant byte first
static unsigned int keyed_big(const unsigned char *bytes)
{
    // each byte widens before its shift
    return ((unsigned int)bytes[0] << 24u) | ((unsigned int)bytes[1] << 16u) | ((unsigned int)bytes[2] << 8u) |
           (unsigned int)bytes[3];
}

// `count` bytes as a number, the least significant byte first
static unsigned int keyed_little(const unsigned char *bytes, unsigned int count)
{
    unsigned int number = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        number |= (unsigned int)bytes[at] << (8u * at);
    }
    return number;
}

// the cell for the pixels of the raster, whose size is there. The answer is REDDO2D_READ or a refusal
static unsigned int keyed_raster(const KeyedFile *file, unsigned int width, unsigned int height)
{
    Raster *const raster = file->args->raster;
    if ((width == 0u) || (height == 0u) || (width > REDDO2D_PNG_SIDE) || (height > REDDO2D_PNG_SIDE))
    {
        return REDDO2D_RANGE;
    }
    raster->width = width;
    raster->height = height;
    // a side is REDDO2D_PNG_SIDE at most, and the bytes fit a size
    raster->pixels = (Color *)g_platform_guard->temporary_buf_alloc((embed_word)width * height * EMBED_SIZEOF(Color),
                                                                    file->args->owner);
    return (raster->pixels != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
}

// The PNG `file` into `out`, with the index 0 clear, and with no other `tRNS`. The answer is its bytes, 0 for a file
// that is not whole
static unsigned int keyed_png_put(const KeyedFile *file, unsigned char *out)
{
    unsigned int at = KEYED_PNG;
    unsigned int put = KEYED_PNG;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = file->bytes, .bytes = KEYED_PNG);
    while (((file->size - at) >= KEYED_CHUNK) && (keyed_big(file->bytes + at) <= (file->size - at - KEYED_CHUNK)))
    {
        const unsigned int whole = keyed_big(file->bytes + at) + KEYED_CHUNK;
        const unsigned int kept = keyed_is(file, at + 4u, "tRNS", 4u) ? 0u : whole;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out + put, .src = file->bytes + at, .bytes = kept);
        put += kept;
        if (keyed_is(file, at + 4u, "PLTE", 4u))
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out + put, .src = s_clear, .bytes = EMBED_SIZEOF(s_clear));
            put += EMBED_SIZEOF(s_clear);
        }
        at += whole;
    }
    return (at == file->size) ? put : 0u;
}

static unsigned int keyed_png(const KeyedFile *file)
{
    if (file->size < (KEYED_HEIGHT + 4u))
    {
        return REDDO2D_UNREAD;
    }
    // a file can have more than one chunk of colors only where it is faulty, and each gives one chunk more
    const embed_word room = ((embed_word)file->size * 2u) + EMBED_SIZEOF(s_clear);
    unsigned char *const copy = g_platform_guard->temporary_buf_alloc(room, file->args->owner);
    if (copy == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    const unsigned int size = keyed_png_put(file, copy);
    unsigned int answer =
        (size != 0u) ? keyed_raster(file, keyed_big(file->bytes + KEYED_WIDTH), keyed_big(file->bytes + KEYED_HEIGHT))
                     : REDDO2D_UNREAD;
    if (answer == REDDO2D_READ)
    {
        Raster whole = *file->args->raster;
        const unsigned int read =
            EMBED_CALL(formats_png.read, PngCfg, .bytes = copy, .size = size, .raster = &whole,
                       .capacity = (unsigned long long)whole.width * whole.height, .width_max = whole.width,
                       .height_max = whole.height, .owner = file->args->owner);
        answer = (read == PNG_READ) ? REDDO2D_READ : ((read == PNG_NO_CELL) ? REDDO2D_NO_CELL : REDDO2D_UNREAD);
    }
    g_platform_guard->buf_release(copy, file->args->owner);
    return answer;
}

static unsigned int keyed_xyz(const KeyedFile *file)
{
    unsigned int answer = keyed_raster(file, keyed_little(file->bytes + 4u, 2u), keyed_little(file->bytes + 6u, 2u));
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const Raster *const raster = file->args->raster;
    const embed_word pixels = (embed_word)raster->width * raster->height;
    unsigned char *const cell = g_platform_guard->temporary_buf_alloc(KEYED_COLORS + pixels, file->args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    const long long made = inflate_zlib_decode(&(EngineBytesRequest){.in = file->bytes + KEYED_XYZ,
                                                                     .in_bytes = file->size - KEYED_XYZ,
                                                                     .out = cell,
                                                                     .out_capacity = KEYED_COLORS + pixels});
    const int whole = made == (long long)(KEYED_COLORS + pixels);
    for (embed_word at = 0u; whole && (at < pixels); at += 1u)
    {
        const unsigned int index = cell[KEYED_COLORS + at];
        const unsigned char *const color = cell + (index * 3u);
        raster->pixels[at] = (index != 0u) ? FORMATS_RGB(color[0], color[1], color[2]) : 0u;
    }
    g_platform_guard->buf_release(cell, file->args->owner);
    return whole ? REDDO2D_READ : REDDO2D_UNREAD;
}

// A BMP of 4 or 8 bits with no compression, from the top or from the foot up. A pixel past the end of the file has the
// index 0
static unsigned int keyed_bmp(const KeyedFile *file)
{
    if (file->size < (KEYED_BMP + KEYED_BMP_INFO))
    {
        return REDDO2D_UNREAD;
    }
    const unsigned char *const head = file->bytes + KEYED_BMP;
    const unsigned int head_size = keyed_little(head, 4u);
    const int core = head_size == KEYED_BMP_CORE;
    const unsigned int side = core ? 2u : 4u;
    const unsigned int width = keyed_little(head + 4u, side);
    const unsigned int tall = keyed_little(head + 4u + side, side);
    // a height below 0 is that of an image from the top, in the two's complement of 32 bits
    const int top = !core && ((tall & 0x80000000u) != 0u);
    const unsigned int height = top ? (0u - tall) : tall;
    const unsigned int bits = keyed_little(head + 6u + (2u * side), 2u);
    const unsigned int packed = core ? 0u : keyed_little(head + 16u, 4u);
    const unsigned int named = core ? 0u : keyed_little(head + 32u, 4u);
    const unsigned int colors = ((named == 0u) || (named > 256u)) ? (1u << (bits & 15u)) : named;
    const unsigned int entry = core ? 3u : 4u;
    const unsigned int palette = KEYED_BMP + head_size;
    const unsigned int start = keyed_little(file->bytes + KEYED_BMP_PIXELS, 4u);
    if (((bits != 4u) && (bits != 8u)) || (packed != 0u) || (head_size > file->size) || (start > file->size))
    {
        return REDDO2D_UNREAD;
    }
    const unsigned int answer = keyed_raster(file, width, height);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const Raster *const raster = file->args->raster;
    // a row goes up to a multiple of 4 bytes
    const embed_word pitch = ((((embed_word)width * bits) + 31u) / 32u) * 4u;
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const unsigned int column = at % width;
        const unsigned int row = top ? (at / width) : (height - 1u - (at / width));
        const embed_word place = start + (pitch * row) + ((bits == 4u) ? (column / 2u) : column);
        const unsigned int byte = (place < file->size) ? file->bytes[place] : 0u;
        const unsigned int index = (bits == 8u) ? byte : (((column % 2u) == 0u) ? (byte >> 4u) : (byte & 15u));
        const embed_word color = palette + ((embed_word)index * entry);
        const int is = (index != 0u) && (index < colors) && ((color + entry) <= file->size);
        // a color of a BMP has its blue first. An index with no color of its own is black
        raster->pixels[at] = is ? FORMATS_RGB(file->bytes[color + 2u], file->bytes[color + 1u], file->bytes[color])
                                : ((index != 0u) ? FORMATS_RGB(0u, 0u, 0u) : 0u);
    }
    return REDDO2D_READ;
}

unsigned int reddo2d_image_keyed_read(const Reddo2dImageKeyedCfg *args)
{
    unsigned long long size = 0ULL;
    args->raster->pixels = EMBED_NULL;
    if (!EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = args->path, .bytes_out = &size) ||
        (size > KEYED_FILE))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    // the file is KEYED_FILE at most, which a size holds
    unsigned char *const cell = g_platform_guard->temporary_buf_alloc((embed_word)size + 1u, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned long long got = 0ULL;
    unsigned int answer = REDDO2D_NAME_UNKNOWN;
    if (EMBED_CALL(reddo2d_game_files.read, Reddo2dGameFilesCfg, .path = args->path, .out = cell, .capacity = size,
                   .bytes_out = &got))
    {
        const KeyedFile file = {.args = args, .bytes = cell, .size = (unsigned int)got};
        answer = keyed_is(&file, 1u, "PNG", 3u)    ? keyed_png(&file)
                 : keyed_is(&file, 0u, "XYZ1", 4u) ? ((file.size > KEYED_XYZ) ? keyed_xyz(&file) : REDDO2D_UNREAD)
                 : keyed_is(&file, 0u, "BM", 2u)   ? keyed_bmp(&file)
                                                   : REDDO2D_UNREAD;
    }
    g_platform_guard->buf_release(cell, args->owner);
    if ((answer != REDDO2D_READ) && (args->raster->pixels != EMBED_NULL))
    {
        g_platform_guard->buf_release(args->raster->pixels, args->owner);
        args->raster->pixels = EMBED_NULL;
    }
    return answer;
}

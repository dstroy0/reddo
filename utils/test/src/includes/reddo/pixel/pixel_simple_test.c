// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_simple_test.c: the check of the readers of BMP, ICO, TGA, PCX and QOI (pixel_simple.c). Each part makes a small
// file byte by byte, in a form that the studio reads and does not write
#include "studio_draws.h"

#define FILE_BYTES 2048u

// the bytes of the file of a part. Bytes of 0 follow it, as they follow a file in a cell
static unsigned char s_file[FILE_BYTES];
static unsigned int s_length;

static void file_begun(void)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_file, .val = 0, .bytes = EMBED_SIZEOF(s_file));
    s_length = 0u;
}

// a number of `width` bytes, the low one first
static void put(unsigned int number, unsigned int width)
{
    pixel_store(s_file, s_length, number);
    s_length += width;
}

static void bytes_put(const unsigned char *bytes, unsigned int count)
{
    pixel_copy(s_file + s_length, bytes, count);
    s_length += count;
}

#define BYTES(...) bytes_put((const unsigned char[]){__VA_ARGS__}, EMBED_SIZEOF(((const unsigned char[]){__VA_ARGS__})))

// the picture of the file, open as the only sprite. The answer is 0 where the file does not read
static int opened(unsigned int type)
{
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, 0u);
    }
    PixelSprite *const sprite = pixel_simple_read(type, s_file, s_length);
    return (sprite != EMBED_NULL) && studio_opened(&s_studio, sprite, "", "file");
}

static void file_checked(unsigned int type, const char *required, const char *what)
{
    if (!opened(type))
    {
        check_that(0, what);
        return;
    }
    rows_checked(required, what);
}

static void unread_checked(unsigned int type, const char *what)
{
    check_that(!opened(type), what);
}

// ---- BMP ----

// the two heads of a bitmap. A `head` of more than 40 bytes has its masks inside, and the caller puts them
static void bitmap_begun(unsigned int width, int height, unsigned int depth, unsigned int packed, unsigned int listed,
                         unsigned int head)
{
    file_begun();
    BYTES('B', 'M');
    put(0u, 4u);
    put(0u, 4u);
    put(0u, 4u);
    put(head, 4u);
    put(width, 4u);
    put((unsigned int)height, 4u);
    put(1u, 2u);
    put(depth, 2u);
    put(packed, 4u);
    put(0u, 4u);
    put(0u, 4u);
    put(0u, 4u);
    put(listed, 4u);
    put(0u, 4u);
}

static void depths_checked(void)
{
    bitmap_begun(3u, 2, 1u, 0u, 0u, 40u);
    put(0x0000ffu, 4u);
    put(0xff0000u, 4u);
    BYTES(0xa0u, 0u, 0u, 0u, 0x40u, 0u, 0u, 0u);
    file_checked(PIXEL_TYPE_BMP, "brb\nrbr\n", "a bitmap of one bit has its foot first");
    bitmap_begun(3u, -1, 4u, 0u, 3u, 40u);
    put(0xff0000u, 4u);
    put(0x00ff00u, 4u);
    put(0x0000ffu, 4u);
    BYTES(0x01u, 0x20u, 0u, 0u);
    file_checked(PIXEL_TYPE_BMP, "rgb\n", "one of four bits, from the top down and with three colors");
    bitmap_begun(3u, 1, 16u, 0u, 0u, 40u);
    BYTES(0x00u, 0x7cu, 0xe0u, 0x03u, 0x1fu, 0x00u, 0u, 0u);
    file_checked(PIXEL_TYPE_BMP, "rgb\n", "one of 16 bits has five for each part");
    bitmap_begun(3u, 1, 16u, 3u, 0u, 40u);
    put(0xf800u, 4u);
    put(0x07e0u, 4u);
    put(0x001fu, 4u);
    BYTES(0x00u, 0xf8u, 0xe0u, 0x07u, 0x1fu, 0x00u, 0u, 0u);
    file_checked(PIXEL_TYPE_BMP, "rgb\n", "and masks after the head give six to the green");
    bitmap_begun(3u, 1, 24u, 0u, 0u, 40u);
    BYTES(0u, 0u, 0xffu, 0u, 0xffu, 0u, 0xffu, 0u, 0u, 0u, 0u, 0u);
    file_checked(PIXEL_TYPE_BMP, "rgb\n", "one of 24 bits");
    bitmap_begun(2u, 1, 32u, 0u, 0u, 40u);
    put(0x00ff0000u, 4u);
    put(0x0000ff00u, 4u);
    file_checked(PIXEL_TYPE_BMP, "rg\n", "one of 32 bits with no alpha is opaque");
    bitmap_begun(2u, 1, 32u, 3u, 0u, 56u);
    put(0x000000ffu, 4u);
    put(0x0000ff00u, 4u);
    put(0x00ff0000u, 4u);
    put(0xff000000u, 4u);
    put(0x800000ffu, 4u);
    put(0x00ffffffu, 4u);
    check_that(opened(PIXEL_TYPE_BMP) && (flat_at(0u, 0, 0) == 0x80ff0000u) && (flat_at(0u, 1, 0) == 0u),
               "the masks of a longer head have an alpha");
    bitmap_begun(1u, 1, 32u, 3u, 0u, 40u);
    put(0x000000ffu, 4u);
    put(0x0000ff00u, 4u);
    put(0x00ff0000u, 4u);
    put(0x800000ffu, 4u);
    file_checked(PIXEL_TYPE_BMP, "r\n", "and those of a short one have none");
}

static void runs_checked(void)
{
    bitmap_begun(4u, 3, 8u, 1u, 4u, 40u);
    put(0u, 4u);
    put(0xff0000u, 4u);
    put(0x00ff00u, 4u);
    put(0x0000ffu, 4u);
    // nine red pixels in a row of four, three pixels of their own, and a step of one pixel before two green ones
    BYTES(9u, 1u, 0u, 0u, 0u, 3u, 1u, 2u, 3u, 0u, 0u, 0u, 0u, 2u, 1u, 0u, 2u, 2u, 0u, 1u);
    file_checked(PIXEL_TYPE_BMP, ".gg.\nrgb.\nrrrr\n", "a bitmap in runs");
    s_length -= 8u;
    file_checked(PIXEL_TYPE_BMP, "....\nrgb.\nrrrr\n", "a file that ends early has the rows before its end");
    s_length -= 5u;
    file_checked(PIXEL_TYPE_BMP, "....\n....\nrrrr\n", "and no part of pixels that are cut");
}

static void bitmap_refusals_checked(void)
{
    bitmap_begun(2u, 1, 2u, 0u, 0u, 40u);
    unread_checked(PIXEL_TYPE_BMP, "a bitmap has no depth of two bits");
    bitmap_begun(2u, 1, 4u, 2u, 0u, 40u);
    unread_checked(PIXEL_TYPE_BMP, "runs of four bits do not read");
    bitmap_begun(2u, 1, 24u, 1u, 0u, 40u);
    unread_checked(PIXEL_TYPE_BMP, "nor do runs of 24 bits");
    bitmap_begun(2u, 1, 24u, 0u, 0u, 12u);
    unread_checked(PIXEL_TYPE_BMP, "nor does the oldest head");
    bitmap_begun(0u, 1, 24u, 0u, 0u, 40u);
    unread_checked(PIXEL_TYPE_BMP, "a bitmap with no width");
    bitmap_begun(2u, 1, 24u, 0u, 0u, 40u);
    s_file[0] = 'X';
    unread_checked(PIXEL_TYPE_BMP, "a file with another mark");
    bitmap_begun(2u, 2, 24u, 0u, 0u, 40u);
    BYTES(0u, 0u, 0xffu, 0xffu, 0u, 0u, 0u, 0u);
    file_checked(PIXEL_TYPE_BMP, "..\nrb\n", "a bitmap with one of its two rows");
}

// ---- ICO ----

static void icon_entry(unsigned int side, unsigned int depth, unsigned int at)
{
    put(side, 1u);
    put(side, 1u);
    put(0u, 2u);
    put(1u, 2u);
    put(depth, 2u);
    put(0u, 4u);
    put(at, 4u);
}

static void icon_begun(unsigned int entries)
{
    file_begun();
    put(0u, 2u);
    put(1u, 2u);
    put(entries, 2u);
}

// the head of a bitmap of an icon, whose height counts the mask too
static void icon_bitmap(unsigned int width, unsigned int depth)
{
    put(40u, 4u);
    put(width, 4u);
    put(2u, 4u);
    put(1u, 2u);
    put(depth, 2u);
    put(0u, 4u);
    put(0u, 4u);
    put(0u, 4u);
    put(0u, 4u);
    put(0u, 4u);
    put(0u, 4u);
}

static void icons_checked(void)
{
    icon_begun(2u);
    icon_entry(1u, 24u, 999u);
    icon_entry(3u, 24u, 38u);
    icon_bitmap(3u, 24u);
    BYTES(0u, 0u, 0xffu, 0u, 0xffu, 0u, 0xffu, 0u, 0u, 0u, 0u, 0u, 0x40u, 0u, 0u, 0u);
    file_checked(PIXEL_TYPE_ICO, "r.b\n", "the largest image of an icon with its mask");
    icon_begun(1u);
    icon_entry(2u, 32u, 22u);
    icon_bitmap(2u, 32u);
    put(0xffff0000u, 4u);
    put(0x00000000u, 4u);
    put(0xffffffffu, 4u);
    file_checked(PIXEL_TYPE_ICO, "r.\n", "an image of 32 bits has its alpha, and its mask goes by");
    icon_begun(1u);
    icon_entry(0u, 32u, 999u);
    unread_checked(PIXEL_TYPE_ICO, "an image past the end of the file");
    icon_begun(0u);
    unread_checked(PIXEL_TYPE_ICO, "an icon with no image");
    icon_begun(1u);
    icon_entry(2u, 32u, 22u);
    put(0x474e5089u, 4u);
    unread_checked(PIXEL_TYPE_ICO, "a PNG with no head");
    for (unsigned int at = 0u; at < 8u; at += 1u)
    {
        put(0x01000000u, 4u);
    }
    unread_checked(PIXEL_TYPE_ICO, "and one that does not read");
}

// ---- TGA ----

static void targa_begun(unsigned int type, unsigned int width, unsigned int height, unsigned int bits,
                        unsigned int flags)
{
    file_begun();
    put(0u, 1u);
    put(0u, 1u);
    put(type, 1u);
    put(0u, 2u);
    put(0u, 2u);
    put(0u, 1u);
    put(0u, 4u);
    put(width, 2u);
    put(height, 2u);
    put(bits, 1u);
    put(flags, 1u);
}

static void targas_checked(void)
{
    targa_begun(1u, 3u, 1u, 8u, 0u);
    // two bytes of an id, and a map of two colors of 24 bits
    s_file[0] = 2u;
    s_file[1] = 1u;
    s_file[5] = 2u;
    s_file[7] = 24u;
    BYTES('i', 'd', 0u, 0u, 0xffu, 0xffu, 0u, 0u, 0u, 1u, 0u);
    file_checked(PIXEL_TYPE_TGA, "rbr\n", "a picture with a map of colors");
    targa_begun(2u, 3u, 1u, 16u, 0u);
    BYTES(0x00u, 0x7cu, 0xe0u, 0x03u, 0x1fu, 0x00u);
    file_checked(PIXEL_TYPE_TGA, "rgb\n", "one of 16 bits");
    targa_begun(2u, 1u, 2u, 24u, 0x20u);
    BYTES(0u, 0u, 0xffu, 0xffu, 0u, 0u);
    file_checked(PIXEL_TYPE_TGA, "r\nb\n", "one of 24 bits from the top down");
    targa_begun(3u, 2u, 1u, 8u, 0u);
    BYTES(0xffu, 0x00u);
    file_checked(PIXEL_TYPE_TGA, "wk\n", "one of grays");
    targa_begun(10u, 2u, 2u, 24u, 0u);
    BYTES(0x81u, 0xffu, 0u, 0u, 0x05u, 0u, 0u, 0xffu, 0u, 0xffu, 0u);
    file_checked(PIXEL_TYPE_TGA, "rg\nbb\n", "one in runs, from the foot up and with a run past its end");
    targa_begun(10u, 2u, 2u, 24u, 0u);
    BYTES(0x81u, 0xffu, 0u, 0u);
    file_checked(PIXEL_TYPE_TGA, "..\nbb\n", "one that ends early");
    targa_begun(5u, 2u, 1u, 8u, 0u);
    unread_checked(PIXEL_TYPE_TGA, "a type that TGA does not have");
    targa_begun(2u, 2u, 1u, 4u, 0u);
    unread_checked(PIXEL_TYPE_TGA, "a pixel of four bits");
    targa_begun(2u, 2u, 1u, 40u, 0u);
    unread_checked(PIXEL_TYPE_TGA, "and one of 40");
}

// ---- PCX ----

static void paint_begun(unsigned int bits, unsigned int planes, unsigned int width, unsigned int pitch)
{
    file_begun();
    BYTES(10u, 5u, 1u);
    put(bits, 1u);
    put(0u, 4u);
    put(width - 1u, 2u);
    put(0u, 2u);
    put(0u, 4u);
    BYTES(0u, 0u, 0u, 0xffu, 0u, 0u, 0u, 0xffu, 0u, 0u, 0u, 0xffu);
    s_length = 65u;
    put(planes, 1u);
    put(pitch, 2u);
    s_length = 128u;
}

static void paints_checked(void)
{
    paint_begun(1u, 2u, 4u, 1u);
    BYTES(0x50u, 0x30u);
    file_checked(PIXEL_TYPE_PCX, "krgb\n", "two planes of bits count the 16 colors of the head");
    paint_begun(8u, 1u, 6u, 6u);
    BYTES(1u, 2u, 3u, 0xc3u, 1u, 12u);
    s_length += 768u;
    // the map of 256 colors ends the file
    s_file[s_length - 768u + 3u] = 0xffu;
    s_file[s_length - 768u + 7u] = 0xffu;
    s_file[s_length - 768u + 11u] = 0xffu;
    file_checked(PIXEL_TYPE_PCX, "rgbrrr\n", "one plane of bytes counts those at the end of the file");
    paint_begun(8u, 3u, 2u, 2u);
    BYTES(0xc1u, 0xffu, 0u, 0xc2u, 0u, 0u, 0xc1u, 0xffu);
    file_checked(PIXEL_TYPE_PCX, "rb\n", "three planes of bytes are the three parts of a color");
    paint_begun(4u, 1u, 2u, 2u);
    unread_checked(PIXEL_TYPE_PCX, "a plane of four bits does not read");
    paint_begun(8u, 1u, 9u, 2u);
    unread_checked(PIXEL_TYPE_PCX, "nor do rows shorter than the picture");
    paint_begun(8u, 1u, 2u, 2u);
    s_file[0] = 11u;
    unread_checked(PIXEL_TYPE_PCX, "nor does a file with another mark");
}

// ---- QOI ----

static void quites_checked(void)
{
    file_begun();
    BYTES('q', 'o', 'i', 'f', 0u, 0u, 0u, 8u, 0u, 0u, 0u, 1u, 4u, 0u);
    // red, a run, a clear blue, a small step, a step by the green, red from the table, and a color with no alpha
    BYTES(0xfeu, 0xffu, 0u, 0u, 0xc0u, 0xffu, 0u, 0u, 0xffu, 0x80u, 0x79u, 0xaau, 0xa5u, 50u, 0xffu, 9u, 9u, 9u, 0u);
    check_that(opened(PIXEL_TYPE_QOI), "a file with each op of QOI reads");
    check_that((flat_at(0u, 0, 0) == RED) && (flat_at(0u, 1, 0) == RED) && (flat_at(0u, 2, 0) == 0x800000ffu),
               "a color, a run of it, and a color with its alpha");
    check_that((flat_at(0u, 3, 0) == 0x800100feu) && (flat_at(0u, 4, 0) == 0x800d0a05u), "the two kinds of steps");
    check_that((flat_at(0u, 5, 0) == RED) && (flat_at(0u, 6, 0) == 0u) && (flat_at(0u, 7, 0) == 0u),
               "a color of the table, one with no alpha, and the end of a short file");
    s_length = 14u;
    unread_checked(PIXEL_TYPE_QOI, "a head alone does not read");
    file_begun();
    BYTES('q', 'o', 'i', 'g', 0u, 0u, 0u, 1u, 0u, 0u, 0u, 1u, 4u, 0u, 0xc0u);
    unread_checked(PIXEL_TYPE_QOI, "nor does a file with another mark");
}

static void types_checked(void)
{
    unread_checked(PIXEL_TYPE_PNG, "a type with a reader of its own does not go through this one");
    PixelPlain *const plain = pixel_plain_work(1u, 1u);
    Reddo2dShadow out;
    pixel_out_begun(&out);
    check_that(!pixel_simple_written(PIXEL_TYPE_PNG, plain, &out), "nor does its writer");
    reddo2d_shadow_ended(&out);
    pixel_cell_free(plain);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    depths_checked();
    runs_checked();
    bitmap_refusals_checked();
    icons_checked();
    targas_checked();
    paints_checked();
    quites_checked();
    types_checked();
    studio_ended(&s_studio);
    return check_ended();
}

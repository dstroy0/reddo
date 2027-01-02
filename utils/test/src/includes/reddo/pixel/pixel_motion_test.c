// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_motion_test.c: the check of the readers of GIF and of FLI and FLC (pixel_motion.c). Each part makes a small
// file byte by byte, with the forms of a frame that the studio reads and does not write
#include "studio_draws.h"

#define FILE_BYTES 4096u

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

// the sprite `read` open as the only one: 1, or 0 for no sprite
static int opened(PixelSprite *read)
{
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, 0u);
    }
    return (read != EMBED_NULL) && studio_opened(&s_studio, read, "", "file");
}

// ---- GIF ----

// the head of a GIF with a palette of red, green, blue and white
static void gif_begun(unsigned int width, unsigned int height)
{
    file_begun();
    BYTES('G', 'I', 'F', '8', '9', 'a');
    put(width, 2u);
    put(height, 2u);
    BYTES(0x81u, 0u, 0u);
    BYTES(0xffu, 0u, 0u, 0u, 0xffu, 0u, 0u, 0u, 0xffu, 0xffu, 0xffu, 0xffu);
}

// the control of the next image: what becomes of it, its time in hundredths, and its clear place where `clears` is 1
static void gif_control(unsigned int dispose, unsigned int delay, unsigned int clears, unsigned int clear)
{
    BYTES(0x21u, 0xf9u, 4u);
    put((dispose << 2u) | clears, 1u);
    put(delay, 2u);
    put(clear, 1u);
    put(0u, 1u);
}

// The places of an image as codes of 3 bits. A clear code goes before each place, and thus no code needs a fourth bit
static void gif_places(const char *places)
{
    unsigned int bits = 0u;
    unsigned int held = 0u;
    put(2u, 1u);
    const unsigned int size_at = s_length;
    put(0u, 1u);
    for (unsigned int at = 0u; at < pixel_length(places); at += 1u)
    {
        held |= (4u | ((unsigned int)(places[at] - '0') << 3u)) << bits;
        bits += 6u;
        while (bits >= 8u)
        {
            put(held & 0xffu, 1u);
            held >>= 8u;
            bits -= 8u;
        }
    }
    // the code of the end
    put((held | (5u << bits)) & 0xffffu, 2u);
    s_file[size_at] = (unsigned char)(s_length - size_at - 1u);
    put(0u, 1u);
}

static void gif_image(const unsigned int *box, unsigned int flags)
{
    put(0x2cu, 1u);
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        put(box[at], 2u);
    }
    put(flags, 1u);
}

static void gif_frames_checked(void)
{
    gif_begun(3u, 2u);
    // the mark of a loop, which the reader passes by
    BYTES(0x21u, 0xffu, 11u, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3u, 1u, 0u, 0u, 0u);
    gif_control(2u, 5u, 0u, 0u);
    gif_image((const unsigned int[4]){0u, 0u, 3u, 2u}, 0u);
    gif_places("012012");
    gif_control(3u, 0u, 0u, 0u);
    gif_image((const unsigned int[4]){1u, 0u, 1u, 1u}, 0u);
    gif_places("3");
    gif_control(0u, 7u, 1u, 1u);
    gif_image((const unsigned int[4]){0u, 0u, 2u, 1u}, 0u);
    gif_places("01");
    // an image with a palette of its own, which goes past the sides
    gif_image((const unsigned int[4]){2u, 1u, 2u, 2u}, 0x80u);
    BYTES(0u, 0u, 0u, 0xffu, 0xffu, 0xffu);
    gif_places("1000");
    gif_image((const unsigned int[4]){5u, 5u, 1u, 1u}, 0u);
    gif_places("0");
    put(0x3bu, 1u);
    check_that(opened(pixel_gif_read(s_file, s_length)) && (studio_sprite(&s_studio)->frames == 5u),
               "a GIF of five frames reads");
    frame_checked(0u, "rgb\nrgb\n", "the first frame has its whole picture");
    frame_checked(1u, ".w.\n...\n", "a frame after one that goes away begins with no picture");
    frame_checked(2u, "r..\n...\n", "a frame that goes back leaves the picture before it, and the clear place stays");
    frame_checked(3u, "r..\n..w\n", "a palette of its own, and the pixels past the sides go away");
    frame_checked(4u, "r..\n..w\n", "a frame beside the picture changes nothing");
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    check_that((pixel_duration(sprite, 0u) == 50u) && (pixel_duration(sprite, 1u) == 100u) &&
                   (pixel_duration(sprite, 2u) == 70u),
               "the frames have their times, and a time of 0 is a tenth of a second");
}

static void gif_rows_checked(void)
{
    gif_begun(1u, 5u);
    gif_image((const unsigned int[4]){0u, 0u, 1u, 5u}, 0x40u);
    gif_places("01230");
    check_that(opened(pixel_gif_read(s_file, s_length)), "a GIF with woven rows reads");
    rows_checked("r\nw\nb\nr\ng\n", "each row goes to its place");
}

static void gif_refusals_checked(void)
{
    gif_begun(1u, 1u);
    put(0x3bu, 1u);
    check_that(!opened(pixel_gif_read(s_file, s_length)), "a GIF with no image does not read");
    s_file[0] = 'X';
    check_that(!opened(pixel_gif_read(s_file, s_length)), "nor does a file with another mark");
    gif_begun(2u, 1u);
    check_that(!opened(pixel_gif_read(s_file, 12ULL)), "nor does a head that is cut");
    gif_image((const unsigned int[4]){0u, 0u, 2u, 1u}, 0u);
    BYTES(2u, 1u, 0xffu);
    check_that(opened(pixel_gif_read(s_file, s_length)), "a GIF whose image is cut reads");
    rows_checked("rr\n", "and the pixels that it lacks have the first color");
}

// ---- FLI and FLC ----

static unsigned int s_frame;
static unsigned int s_chunk;

static void fli_begun(unsigned int mark, unsigned int frames, unsigned int speed)
{
    file_begun();
    put(0u, 4u);
    put(mark, 2u);
    put(frames, 2u);
    put(4u, 2u);
    put(2u, 2u);
    put(8u, 4u);
    put(speed, 4u);
    s_length = 128u;
}

static void frame_begun(unsigned int type, unsigned int chunks)
{
    s_frame = s_length;
    put(0u, 4u);
    put(type, 2u);
    put(chunks, 2u);
    put(0u, 8u);
}

static void chunk_begun(unsigned int type)
{
    s_chunk = s_length;
    put(0u, 4u);
    put(type, 2u);
}

// the size of a part from `at` to the end of the file written at its start. The size is below 65536
static void size_put(unsigned int at)
{
    s_file[at] = (unsigned char)((s_length - at) & 0xffu);
    s_file[at + 1u] = (unsigned char)((s_length - at) >> 8u);
}

// the sizes of the open chunk and of the open frame written
static void chunk_ended(void)
{
    size_put(s_chunk);
    size_put(s_frame);
}

// the palette of red, green, blue and white in a chunk of the type `type`, with `most` for a full part
static void palette_put(unsigned int type, unsigned int most)
{
    chunk_begun(type);
    put(1u, 2u);
    put(0u, 1u);
    put(4u, 1u);
    for (unsigned int part = 0u; part < 12u; part += 1u)
    {
        put(((part == 0u) || (part == 4u) || (part >= 8u)) ? most : 0u, 1u);
    }
    chunk_ended();
}

static void fli_frames_checked(void)
{
    fli_begun(0xaf11u, 5u, 7u);
    // a chunk before the frames that is none of them
    frame_begun(0xf100u, 0u);
    size_put(s_frame);
    frame_begun(0xf1fau, 2u);
    palette_put(4u, 0xffu);
    chunk_begun(15u);
    // a row of one color, and a row of four pixels of their own
    BYTES(1u, 4u, 1u, 1u, 0xfcu, 0u, 1u, 2u, 3u);
    chunk_ended();
    frame_begun(0xf1fau, 1u);
    chunk_begun(12u);
    // one line from the row 1 on: a pixel after the first, and a run of two
    BYTES(1u, 0u, 1u, 0u, 2u, 1u, 1u, 3u, 0u, 0xfeu, 0u);
    chunk_ended();
    frame_begun(0xf1fau, 1u);
    chunk_begun(7u);
    // two lines: one row passed, its last pixel, a pair of pixels, and then a pair past the foot of the picture
    BYTES(2u, 0u, 0xffu, 0xffu, 2u, 0x80u, 1u, 0u, 0u, 1u, 1u, 1u, 1u, 0u, 0u, 0xffu, 2u, 3u);
    chunk_ended();
    frame_begun(0xf1fau, 1u);
    chunk_begun(13u);
    chunk_ended();
    frame_begun(0xf1fau, 1u);
    chunk_begun(16u);
    BYTES(1u, 2u, 3u, 0u, 0u, 3u, 2u, 1u);
    chunk_ended();
    check_that(opened(pixel_fli_read(s_file, s_length)) && (studio_sprite(&s_studio)->frames == 5u),
               "an FLI of five frames reads");
    frame_checked(0u, "gggg\nrgbw\n", "the runs of a whole picture");
    frame_checked(1u, "gggg\nrwrr\n", "the lines that changed");
    frame_checked(2u, "gggg\nggrb\n", "the pairs of an FLC, with the last pixel of a row");
    frame_checked(3u, "rrrr\nrrrr\n", "a picture of the first color");
    frame_checked(4u, "gbwr\nrwbg\n", "and a picture with no runs");
    check_that(pixel_duration(studio_sprite(&s_studio), 0u) == 100u, "an FLI counts its time in 70ths of a second");
}

static void fli_colors_checked(void)
{
    fli_begun(0xaf12u, 1u, 0u);
    frame_begun(0xf1fau, 2u);
    palette_put(11u, 0x3fu);
    chunk_begun(15u);
    BYTES(1u, 4u, 0u, 1u, 4u, 2u);
    chunk_ended();
    check_that(opened(pixel_fli_read(s_file, s_length)) && (flat_at(0u, 0, 0) == 0xfffc0000u) &&
                   (flat_at(0u, 0, 1) == 0xff0000fcu),
               "a palette of 6 bits for a part");
    check_that(pixel_duration(studio_sprite(&s_studio), 0u) == 14u, "an FLC with no time has one of 14 milliseconds");
    fli_begun(0xaf12u, 1u, 30u);
    frame_begun(0xf1fau, 2u);
    chunk_begun(4u);
    // a packet of 256 colors after three that it passes, which the file does not have
    BYTES(1u, 0u, 3u, 0u, 9u);
    chunk_ended();
    chunk_begun(99u);
    chunk_ended();
    check_that(opened(pixel_fli_read(s_file, s_length)) && (pixel_duration(studio_sprite(&s_studio), 0u) == 30u),
               "a palette that is cut and a chunk of another type go by");
    fli_begun(0xaf13u, 1u, 30u);
    check_that(!opened(pixel_fli_read(s_file, s_length)), "a file with another mark does not read");
    fli_begun(0xaf11u, 0u, 30u);
    check_that(!opened(pixel_fli_read(s_file, s_length)), "nor does one of no frames");
}

// a sprite written past the sides that a file holds
static void written_checked(void)
{
    PixelSprite *const sprite = sprite_begun(300u, 2u, PIXEL_RGB, STUDIO_PENCIL);
    Reddo2dShadow out;
    pixel_out_begun(&out);
    check_that(!pixel_fli_written(sprite, &(PixelExport){.scale = 300u, .layer = PIXEL_NONE}, &out),
               "an FLC has no side of 90000 pixels");
    reddo2d_shadow_ended(&out);
    dragged(BUTTON_FORE, 0, 0, 299, 0, 0u);
    pixel_out_begun(&out);
    check_that(pixel_fli_written(studio_sprite(&s_studio), &(PixelExport){.scale = 1u, .layer = PIXEL_NONE}, &out),
               "a row longer than one run goes out");
    unsigned long long length = reddo2d_shadow_size(&out);
    unsigned char *const bytes = (unsigned char *)pixel_cell(length + 8ULL);
    (void)reddo2d_shadow_read(&out, 0ULL, bytes, length);
    reddo2d_shadow_ended(&out);
    check_that(opened(pixel_fli_read(bytes, length)) && (flat_at(0u, 0, 0) == RED) && (flat_at(0u, 299, 0) == RED),
               "and comes back whole");
    pixel_cell_free(bytes);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    gif_frames_checked();
    gif_rows_checked();
    gif_refusals_checked();
    fli_frames_checked();
    fli_colors_checked();
    written_checked();
    studio_ended(&s_studio);
    return check_ended();
}

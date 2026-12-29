// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// webp_read_test.c: the check of the WebP reader. Images of each kind go through the writer and come back. A lossless
// one has the same pixels. A lossy one has the same alpha, and colors near those before.
//
// `harness.py reddo2d webp-read` puts files of the library of WebP into build/webp_reference, each with the pixels that
// the library reads from it. The check reads those files to the same pixels, byte for byte. With no such folder it has
// the files of the writer alone. Last, a damaged file is a refusal or some picture, and it stays inside the room
#include "../../../check/check.h"
#include "formats/png/png.h"
#include "formats/webp/webp.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define CHECK_SIDE 1600u
#define CHECK_PIXELS (CHECK_SIDE * CHECK_SIDE)
#define CHECK_FILE (12u * CHECK_PIXELS)
// the pixels after the room that must stay, and their value
#define CHECK_GUARD 64u
#define CHECK_GUARD_COLOR 0x5aa5c33cu
#define CHECK_DAMAGES 400u
#define CHECK_REFERENCE "../webp_reference"

static Color s_pixels[CHECK_PIXELS];
static Color s_read[CHECK_PIXELS + CHECK_GUARD];
static unsigned char s_file[CHECK_FILE];
static unsigned int s_random = 1u;
static unsigned int s_references;

static unsigned int random_next(void)
{
    // the low bits of the state have short periods, and thus the answer takes the high ones
    s_random = (s_random * 1664525u) + 1013904223u;
    return s_random >> 8u;
}

// The file of `size` bytes read into the room of the check, which holds `capacity` pixels. The pixels after the room
// stay as they were
static unsigned int file_read(unsigned long long size, unsigned long long capacity, Raster *raster)
{
    for (unsigned int at = 0u; at < CHECK_GUARD; at += 1u)
    {
        s_read[capacity + at] = CHECK_GUARD_COLOR;
    }
    *raster = (Raster){.pixels = s_read};
    const unsigned int answer = EMBED_CALL(formats_webp.read, WebpCfg, .file = s_file, .file_bytes = size,
                                           .picture = raster, .capacity = capacity, .owner = g_view_owner);
    int kept = 1;
    for (unsigned int at = 0u; at < CHECK_GUARD; at += 1u)
    {
        kept = kept && (s_read[capacity + at] == CHECK_GUARD_COLOR);
    }
    check_that(kept, "a read writes no pixel past its room");
    return answer;
}

// the mean square of the difference of the colors of the opaque pixels, and 1 in `alpha` where each alpha is the same
static double colors_apart(unsigned int count, int *alpha)
{
    double sum = 0.0;
    *alpha = 1;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const Color one = s_pixels[at];
        const Color other = s_read[at];
        *alpha = *alpha && (ALPHA_OF(one) == ALPHA_OF(other));
        for (unsigned int shift = 0u; (ALPHA_OF(one) != 0u) && (shift < 24u); shift += 8u)
        {
            // each channel is a byte
            const double apart = (double)((one >> shift) & 0xffu) - (double)((other >> shift) & 0xffu);
            sum += apart * apart;
        }
    }
    return sum / (3.0 * (double)count);
}

// the image of `width` by `height` in the pixels of the check written in each form, and read back
static void image_checked(const char *name, unsigned int width, unsigned int height, double most)
{
    const Raster source = {.width = width, .height = height, .pixels = s_pixels};
    const unsigned int count = width * height;
    for (unsigned int at = 0u; at < 5u; at += 1u)
    {
        static const unsigned int s_efforts[] = {0u, 3u, 6u, 1u, 4u};
        const int lossy = at >= 3u;
        unsigned long long size = 0ULL;
        WebpCfg webp = {.width = width,
                        .height = height,
                        .raster = &source,
                        .effort = s_efforts[at],
                        .lossy = lossy,
                        .quality = 90u,
                        .out = s_file,
                        .size_out = &size,
                        .owner = g_view_owner};
        webp.room = formats_webp.bound(&webp);
        check_that((webp.room <= CHECK_FILE) && (formats_webp.written(&webp) == WEBP_WRITTEN), name);
        Raster raster;
        WebpPicture picture = {0};
        check_that((EMBED_CALL(formats_webp.sized, WebpCfg, .file = s_file, .file_bytes = size, .image = &picture) ==
                    WEBP_READ) &&
                       (picture.width == width) && (picture.height == height) && (picture.frames == 1u),
                   "the head of a file gives its sides");
        check_that((file_read(size, count, &raster) == WEBP_READ) && (raster.width == width) &&
                       (raster.height == height),
                   "a file of the writer reads");
        int alpha = 0;
        const double apart = colors_apart(count, &alpha);
        const int same = EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_pixels, .other = s_read,
                                    .bytes = count * EMBED_SIZEOF(Color)) == 0;
        check_that(lossy ? (alpha && (apart <= most)) : same, name);
        check_that(file_read(size, count - 1u, &raster) == WEBP_LARGE, "a room too small is a refusal");
    }
}

// an image of `colors` colors, or of noise for 0, with clear pixels in some of its squares
static void image_made(unsigned int width, unsigned int height, unsigned int colors)
{
    static Color s_colors[256];
    for (unsigned int at = 0u; at < 256u; at += 1u)
    {
        s_colors[at] = (random_next() << 8u) ^ random_next();
    }
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const unsigned int place = ((at % width) / 9u) + ((at / width) / 7u);
        s_pixels[at] = (colors == 0u) ? ((random_next() << 8u) ^ random_next())
                                      : s_colors[(place + (random_next() % 2u)) % colors];
    }
}

// a slope of colors with an alpha that goes down
static void ramp_made(unsigned int width, unsigned int height)
{
    for (unsigned int y = 0u; y < height; y += 1u)
    {
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            s_pixels[(y * width) + x] =
                RGBA((x * 255u) / width, (y * 255u) / height, 128u, 255u - ((x * 255u) / (2u * width)));
        }
    }
}

// a file of the library read to the pixels that lie beside it
static void reference_checked(void *context, const char *name, int folder)
{
    (void)context;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = PATH_MAX_LEN);
    if ((folder != 0) || (length < 6u) ||
        !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name + length - 5u, .other = ".webp", .cap = 6u))
    {
        return;
    }
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, CHECK_REFERENCE);
    mmgr_line_ch(&line, 0x2f);
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    unsigned long long size = 0ULL;
    unsigned long long raw = 0ULL;
    check_that(platform_file_read(path, s_file, CHECK_FILE, &size), name);
    Raster raster;
    const unsigned int answer = file_read(size, CHECK_PIXELS, &raster);
    // the pixels of the library lie in the file of the same name with another end
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = path + line.at - 4u, .src = "raw", .bytes = 4u);
    check_that(platform_file_read(path, s_pixels, EMBED_SIZEOF(s_pixels), &raw) && (answer == WEBP_READ) &&
                   (raw == ((unsigned long long)raster.width * raster.height * EMBED_SIZEOF(Color))) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_pixels, .other = s_read, .bytes = (embed_word)raw) == 0),
               name);
    s_references += 1u;
}

// An animation of two frames of the writer, whose first frame comes back. The same frame in a larger picture, with a
// place of its own, then has clear pixels round it
static void animation_checked(void)
{
    const unsigned int width = 30u;
    const unsigned int height = 20u;
    unsigned long long at = WEBP_HEAD_BYTES;
    ramp_made(width, height);
    const Raster source = {.width = width, .height = height, .pixels = s_pixels};
    WebpCfg webp = {.width = width, .height = height, .raster = &source, .effort = 2u, .owner = g_view_owner};
    for (unsigned int frame = 0u; frame < 2u; frame += 1u)
    {
        unsigned long long size = 0ULL;
        webp.out = s_file + at;
        webp.room = CHECK_FILE - at;
        webp.size_out = &size;
        check_that(formats_webp.frame(&webp) == WEBP_WRITTEN, "a frame writes");
        at += size;
    }
    unsigned long long head = 0ULL;
    webp.out = s_file;
    webp.bytes = at - WEBP_HEAD_BYTES;
    webp.alpha = 1;
    webp.size_out = &head;
    check_that(formats_webp.head(&webp) == WEBP_WRITTEN, "the head of an animation writes");
    Raster raster;
    WebpPicture picture = {0};
    check_that(
        (EMBED_CALL(formats_webp.sized, WebpCfg, .file = s_file, .file_bytes = at, .image = &picture) == WEBP_READ) &&
            (picture.frames == 2u),
        "the head of an animation gives its frames");
    check_that((file_read(at, width * height, &raster) == WEBP_READ) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_pixels, .other = s_read,
                               .bytes = width * height * EMBED_SIZEOF(Color)) == 0),
               "an animation gives its first frame");
    // a picture of 40 by 30 pixels, and the frame at 6 across and 4 down, which the file has in twos
    s_file[24] = 39u;
    s_file[27] = 29u;
    s_file[WEBP_HEAD_BYTES + 8u] = 3u;
    s_file[WEBP_HEAD_BYTES + 11u] = 2u;
    int placed = (file_read(at, 40u * 30u, &raster) == WEBP_READ) && (raster.width == 40u) && (raster.height == 30u);
    for (unsigned int place = 0u; place < (40u * 30u); place += 1u)
    {
        const unsigned int x = place % 40u;
        const unsigned int y = place / 40u;
        const int inside = (x >= 6u) && (x < 36u) && (y >= 4u) && (y < 24u);
        placed = placed && (s_read[place] == (inside ? s_pixels[((y - 4u) * width) + x - 6u] : 0u));
    }
    check_that(placed, "a frame stands at its place in the picture");
    s_file[WEBP_HEAD_BYTES + 8u] = 6u;
    check_that(file_read(at, 40u * 30u, &raster) == WEBP_UNREAD, "a frame past the picture is a refusal");
}

// a file with one byte changed or its end cut off
static void damaged_checked(int lossy)
{
    ramp_made(61u, 47u);
    const Raster source = {.width = 61u, .height = 47u, .pixels = s_pixels};
    unsigned long long size = 0ULL;
    WebpCfg webp = {.width = 61u,
                    .height = 47u,
                    .raster = &source,
                    .effort = 4u,
                    .lossy = lossy,
                    .quality = 60u,
                    .out = s_file,
                    .size_out = &size,
                    .owner = g_view_owner};
    webp.room = formats_webp.bound(&webp);
    check_that(formats_webp.written(&webp) == WEBP_WRITTEN, "a file to damage writes");
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    unsigned int refused = 0u;
    for (unsigned int turn = 0u; turn < CHECK_DAMAGES; turn += 1u)
    {
        const unsigned long long at = random_next() % size;
        const unsigned char was = s_file[at];
        // a byte of a random number
        s_file[at] = (unsigned char)random_next();
        Raster raster;
        const unsigned long long cut = ((turn % 4u) == 0u) ? (random_next() % size) : size;
        refused += (file_read(cut, 61u * 47u, &raster) != WEBP_READ) ? 1u : 0u;
        s_file[at] = was;
    }
    check_that(refused >= (CHECK_DAMAGES / 5u), "a file with no end is a refusal");
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of a refused read goes back");
}

int program_main(int word_count, char **words)
{
    static const unsigned int s_sizes[][3] = {{1u, 1u, 1u},    {2u, 1u, 2u},       {1u, 9u, 3u},
                                              {33u, 17u, 2u},  {35u, 20u, 4u},     {40u, 31u, 16u},
                                              {61u, 50u, 17u}, {300u, 200u, 256u}, {100u, 80u, 0u}};
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_sizes) / EMBED_SIZEOF(s_sizes[0])); at += 1u)
    {
        image_made(s_sizes[at][0], s_sizes[at][1], s_sizes[at][2]);
        // small squares of random colors lose most of their chroma
        image_checked("an image of few colors reads back", s_sizes[at][0], s_sizes[at][1], 65025.0);
    }
    ramp_made(257u, 140u);
    image_checked("a slope of colors reads back near its colors", 257u, 140u, 12.0);
    animation_checked();
    damaged_checked(0);
    damaged_checked(1);
    (void)platform_folder_listed(CHECK_REFERENCE, reference_checked, EMBED_NULL);
    char text[64];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "  files of the library: ");
    mmgr_line_decimal(&line, s_references, 1u);
    mmgr_line_ch(&line, 10);
    platform_terminal_write(0, text, mmgr_line_finish(&line));
    return check_ended();
}

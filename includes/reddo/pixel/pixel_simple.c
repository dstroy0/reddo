// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_simple.c: the formats of one picture with no codec of their own in the libraries: BMP, TGA, PCX, QOI and the
// images of an ICO. A number past the end of a file is 0, and a cut file gives the rows that it has.
//
// The bytes of a file are in a cell, which has 8 bytes of 0 after them. Thus a load of a word at the last byte stays
// inside
#include "pixel.h"

#include "formats/png/png.h"
#include "memoria_operor/memoria_operor.h"

#define BITMAP_HEAD 14ULL
#define BITMAP_HEAD_V4 122u
#define BITMAP_SRGB 0x73524742u
#define BITMAP_PLAIN 0u
#define BITMAP_RUNS 1u
#define BITMAP_MASKS 3u
// the first number of a bitmap in an ICO, and the bytes of a PNG up to the end of its height
#define ICON_BITMAP 40u
#define ICON_PNG_HEAD 24ULL
#define TARGA_HEAD 18ULL
#define PAINT_HEAD 128ULL
#define PAINT_COLORS_BYTES 768ULL
#define PAINT_RUN 0xc0u
#define PAINT_RUN_MOST 63u
#define QUITE_HEAD 14ULL
#define QUITE_PLACES 64u
#define QUITE_RUN_MOST 62u
// the two high bits of each byte of a word, where both are 1
#define HIGH_BITS 0x8080808080808080ULL

typedef struct
{
    const unsigned char *bytes;
    unsigned long long length;
} SimpleFile;

static unsigned int number_at(const SimpleFile *file, unsigned long long at, unsigned int width)
{
    // a number of the heads has 4 bytes at most
    return (unsigned int)pixel_number_at(file->bytes, file->length, at, width);
}

PixelSprite *pixel_sprite_plain(unsigned int width, unsigned int height, unsigned int mode, unsigned int frames)
{
    PixelSprite *const sprite = pixel_sprite_made(width, height, mode);
    if ((sprite == EMBED_NULL) || !pixel_frames_opened(sprite, 0u, frames) || !pixel_layers_opened(sprite, 0u, 1u))
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    return sprite;
}

// the sprite of one plain image, which goes back
static PixelSprite *sprite_of(PixelPlain *plain)
{
    PixelImage *const image = pixel_plain_filed(plain, 0u);
    pixel_cell_free(plain);
    PixelSprite *const sprite =
        (image != EMBED_NULL) ? pixel_sprite_plain(image->width, image->height, PIXEL_RGB, 1u) : EMBED_NULL;
    if (sprite == EMBED_NULL)
    {
        pixel_image_free(image);
        return EMBED_NULL;
    }
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    return sprite;
}

// ---- BMP and the images of an ICO ----

// A part of a color in the word of a pixel: its mask, the place of the lowest bit of it, and its largest value
typedef struct
{
    embed_u32 mask;
    unsigned int shift;
    unsigned int most;
} BitmapPart;

static BitmapPart part_of(embed_u32 mask)
{
    const unsigned int shift = (mask != 0u) ? (unsigned int)__builtin_ctzll(mask) : 0u;
    return (BitmapPart){mask, shift, mask >> shift};
}

// the part of `word` as a number to 255
static unsigned int part_byte(embed_u32 word, BitmapPart part)
{
    const unsigned long long value = (word & part.mask) >> part.shift;
    return (part.most != 0u) ? (unsigned int)(((value * 255ULL) + (part.most / 2u)) / part.most) : 0u;
}

// the head of a bitmap: its sizes, its bits, where its colors and its rows are, and the bytes of a row
typedef struct
{
    unsigned int width;
    unsigned int height;
    unsigned int depth;
    unsigned int packed;
    int down;
    unsigned int colors;
    unsigned long long colors_at;
    unsigned long long from;
    unsigned long long pitch;
    BitmapPart part[4];
} Bitmap;

// the rows of a bitmap of 8 bits in runs: a count and a place, or 0 and an order
static void bitmap_runs_read(const SimpleFile *file, const Bitmap *map, const Color *colors, PixelPlain *image)
{
    unsigned long long at = map->from;
    unsigned int x = 0u;
    unsigned int y = 0u;
    while ((at < file->length) && (y < map->height))
    {
        const unsigned int pair = number_at(file, at, 2u);
        const unsigned int run = pair & 0xffu;
        const unsigned int value = pair >> 8u;
        at += 2ULL;
        embed_u32 *const row = image->pixels + ((embed_word)(map->height - 1u - y) * map->width);
        const unsigned int room = (x < map->width) ? (map->width - x) : 0u;
        const unsigned int length = (run != 0u) ? run : value;
        const unsigned int count = (length < room) ? length : room;
        if (run != 0u)
        {
            for (unsigned int put = 0u; put < count; put += 1u)
            {
                row[x + put] = colors[value];
            }
            x += run;
        }
        else if (value == 0u)
        {
            x = 0u;
            y += 1u;
        }
        else if (value == 1u)
        {
            return;
        }
        else if (value == 2u)
        {
            const unsigned int step = number_at(file, at, 2u);
            x += step & 0xffu;
            y += step >> 8u;
            at += 2ULL;
        }
        else
        {
            const int whole = (at + value) <= file->length;
            pixel_lanes_widened(row + x, file->bytes + at, whole ? count : 0u);
            for (unsigned int put = 0u; whole && (put < count); put += 1u)
            {
                row[x + put] = colors[row[x + put]];
            }
            x += value;
            at += (value + 1u) & ~1u;
        }
    }
}

// the rows of the image with a place of the colors, or a color, for each pixel. The answer is 1 where an alpha shows
static int bitmap_rows_read(const SimpleFile *file, const Bitmap *map, const Color *colors, PixelPlain *image)
{
    int shown = 0;
    for (unsigned int y = 0u; y < map->height; y += 1u)
    {
        const unsigned long long at = map->from + (map->pitch * (map->down ? y : (map->height - 1u - y)));
        embed_u32 *const row = image->pixels + ((embed_word)y * map->width);
        if ((at + map->pitch) > file->length)
        {
            continue;
        }
        if (map->depth <= 8u)
        {
            pixel_bits_widened(row, file->bytes + at, map->depth, map->width);
        }
        for (unsigned int x = 0u; x < map->width; x += 1u)
        {
            if (map->depth <= 8u)
            {
                row[x] = colors[row[x]];
                continue;
            }
            const unsigned int each = map->depth / 8u;
            const embed_u32 word = number_at(file, at + ((unsigned long long)x * each), each);
            const unsigned int alpha = (map->part[3].mask != 0u) ? part_byte(word, map->part[3]) : 255u;
            shown = shown || (alpha != 0u);
            row[x] = RGBA(part_byte(word, map->part[0]), part_byte(word, map->part[1]), part_byte(word, map->part[2]),
                          alpha);
        }
    }
    return shown;
}

// the pixels of an ICO under its mask of one bit made clear
static void bitmap_mask_read(const SimpleFile *file, const Bitmap *map, PixelPlain *image)
{
    const unsigned long long pitch = ((map->width + 31ULL) / 32ULL) * 4ULL;
    embed_u32 *const bits = (embed_u32 *)pixel_work((unsigned long long)map->width * EMBED_SIZEOF(embed_u32));
    for (unsigned int y = 0u; (bits != EMBED_NULL) && (y < map->height); y += 1u)
    {
        const unsigned long long at = map->from + (map->pitch * map->height) + (pitch * (map->height - 1u - y));
        embed_u32 *const row = image->pixels + ((embed_word)y * map->width);
        const unsigned int count = ((at + pitch) <= file->length) ? map->width : 0u;
        pixel_bits_widened(bits, file->bytes + at, 1u, count);
        for (unsigned int x = 0u; x < count; x += 1u)
        {
            row[x] = (bits[x] != 0u) ? 0u : row[x];
        }
    }
    pixel_cell_free(bits);
}

// The head of the bitmap at `at`, with its rows at `data`, 0 for after its colors. An image of an ICO has a height that
// counts its mask too. 1, or 0 for a bitmap that the studio does not read
static int bitmap_head_read(const SimpleFile *file, unsigned long long at, unsigned long long data, int icon,
                            Bitmap *map)
{
    const unsigned int head = number_at(file, at, 4u);
    // the sides have a sign, and a height below 0 has its rows from the top down
    const int tall = (int)number_at(file, at + 8ULL, 4u);
    const unsigned int listed = number_at(file, at + 32ULL, 4u);
    const unsigned int rows = (tall < 0) ? (0u - (unsigned int)tall) : (unsigned int)tall;
    *map = (Bitmap){.width = number_at(file, at + 4ULL, 4u),
                    .height = rows / (icon ? 2u : 1u),
                    .depth = number_at(file, at + 14ULL, 2u),
                    .packed = number_at(file, at + 16ULL, 4u),
                    .down = tall < 0};
    const int masked = map->packed == BITMAP_MASKS;
    const int packs = (map->packed == BITMAP_PLAIN) || masked || ((map->packed == BITMAP_RUNS) && (map->depth == 8u));
    const int depths = (map->depth == 1u) || (map->depth == 4u) || (map->depth == 8u) || (map->depth == 16u) ||
                       (map->depth == 24u) || (map->depth == 32u);
    if ((head < 40u) || !packs || !depths || !pixel_sides_good(map->width, map->height))
    {
        return 0;
    }
    static const embed_u32 s_short[4] = {0x7c00u, 0x03e0u, 0x001fu, 0u};
    static const embed_u32 s_long[4] = {0x00ff0000u, 0x0000ff00u, 0x000000ffu, 0xff000000u};
    for (unsigned int part = 0u; part < 4u; part += 1u)
    {
        embed_u32 mask = (map->depth == 16u) ? s_short[part] : s_long[part];
        mask = ((part == 3u) && (map->depth != 32u)) ? 0u : mask;
        const int given = masked && ((part < 3u) || (head >= 56u));
        mask = given ? number_at(file, at + 40ULL + (4ULL * part), 4u) : ((masked && (part == 3u)) ? 0u : mask);
        map->part[part] = part_of(mask);
    }
    const unsigned int most = (map->depth <= 8u) ? (1u << map->depth) : 0u;
    map->colors = ((listed != 0u) && (listed < most)) ? listed : most;
    map->colors_at = at + head + ((masked && (head == 40u)) ? 12ULL : 0ULL);
    map->from = (data != 0ULL) ? data : (map->colors_at + (4ULL * map->colors));
    map->pitch = ((((unsigned long long)map->width * map->depth) + 31ULL) / 32ULL) * 4ULL;
    return 1;
}

static PixelPlain *bitmap_read(const SimpleFile *file, unsigned long long at, unsigned long long data, int icon)
{
    Bitmap map;
    PixelPlain *const image =
        bitmap_head_read(file, at, data, icon, &map) ? pixel_plain_work(map.width, map.height) : EMBED_NULL;
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    Color colors[PIXEL_COLORS] = {0u};
    for (unsigned int color = 0u; color < map.colors; color += 1u)
    {
        colors[color] = 0xff000000u | (number_at(file, map.colors_at + (4ULL * color), 4u) & 0x00ffffffu);
    }
    if (map.packed == BITMAP_RUNS)
    {
        bitmap_runs_read(file, &map, colors, image);
        return image;
    }
    const int shown = bitmap_rows_read(file, &map, colors, image);
    // many writers leave the alpha of 32 bits at 0, and mean an opaque picture
    const embed_word count = (embed_word)map.width * map.height;
    for (embed_word pixel = 0u; (map.depth == 32u) && !shown && (pixel < count); pixel += 1u)
    {
        image->pixels[pixel] |= 0xff000000u;
    }
    if (icon && (map.depth != 32u))
    {
        bitmap_mask_read(file, &map, image);
    }
    return image;
}

// the largest image of an ICO, a bitmap or a PNG
static PixelPlain *icon_read(const SimpleFile *file)
{
    unsigned int best = 0u;
    unsigned long long at = 0ULL;
    const unsigned int entries = number_at(file, 4ULL, 2u);
    for (unsigned int entry = 0u; entry < entries; entry += 1u)
    {
        const unsigned long long place = 6ULL + (16ULL * entry);
        const unsigned int width = number_at(file, place, 1u);
        // a side of 0 is 256
        const unsigned int side = (width != 0u) ? width : 256u;
        at = (side > best) ? number_at(file, place + 12ULL, 4u) : at;
        best = (side > best) ? side : best;
    }
    if ((best == 0u) || (at >= file->length))
    {
        return EMBED_NULL;
    }
    if (number_at(file, at, 4u) == ICON_BITMAP)
    {
        return bitmap_read(file, at, 0ULL, 1);
    }
    // a PNG has its sides in its first chunk
    const int sized = (at + ICON_PNG_HEAD) <= file->length;
    const unsigned int width = sized ? pixel_turned_at(file->bytes, at + 16ULL) : 0u;
    const unsigned int height = sized ? pixel_turned_at(file->bytes, at + 20ULL) : 0u;
    PixelPlain *const image = pixel_plain_work(width, height);
    if (image != EMBED_NULL)
    {
        Raster raster = {.width = width, .height = height, .pixels = image->pixels};
        if (EMBED_CALL(formats_png.read, PngCfg, .bytes = file->bytes + at, .size = file->length - at,
                       .raster = &raster, .capacity = (unsigned long long)width * height, .width_max = width,
                       .height_max = height, .owner = PIXEL_OWNER) == PNG_READ)
        {
            return image;
        }
    }
    pixel_cell_free(image);
    return EMBED_NULL;
}

// ---- TGA ----

// the color of `bits` bits in `word`, in the order blue, green, red and alpha
static Color targa_color(embed_u32 word, unsigned int bits)
{
    static const BitmapPart s_short[3] = {{0x7c00u, 10u, 31u}, {0x03e0u, 5u, 31u}, {0x001fu, 0u, 31u}};
    switch (bits)
    {
    case 8u:
        return 0xff000000u | (word * 0x010101u);
    case 15u:
    case 16u:
        return FORMATS_RGB(part_byte(word, s_short[0]), part_byte(word, s_short[1]), part_byte(word, s_short[2]));
    case 24u:
        return 0xff000000u | word;
    default:
        return word;
    }
}

static PixelPlain *targa_read(const SimpleFile *file)
{
    const unsigned int type = number_at(file, 2ULL, 1u);
    const unsigned int width = number_at(file, 12ULL, 2u);
    const unsigned int height = number_at(file, 14ULL, 2u);
    const unsigned int bits = number_at(file, 16ULL, 1u);
    const unsigned int kind = type & 7u;
    const unsigned int map_bits = number_at(file, 7ULL, 1u);
    const unsigned int map_each = (map_bits + 7u) / 8u;
    const unsigned int each = (bits + 7u) / 8u;
    const int mapped = kind == 1u;
    const int packed = (type & 8u) != 0u;
    const int known = (kind >= 1u) && (kind <= 3u) && (bits >= 8u) && (bits <= 32u) && (map_each <= 4u);
    PixelPlain *const image = known ? pixel_plain_work(width, height) : EMBED_NULL;
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const unsigned long long map = TARGA_HEAD + number_at(file, 0ULL, 1u);
    // the rows go from the foot up where the bit 5 of the last byte of the head is 0
    const int down = (number_at(file, 17ULL, 1u) & 32u) != 0u;
    unsigned long long at = map + ((unsigned long long)map_each * number_at(file, 5ULL, 2u));
    const embed_word count = (embed_word)width * height;
    embed_word pixel = 0u;
    while ((pixel < count) && (at < file->length))
    {
        // a file with no runs is one run of pixels of their own
        const unsigned int head = packed ? number_at(file, at, 1u) : 0u;
        const embed_word asked = packed ? ((head & 127u) + 1u) : count;
        const embed_word run = (asked < (count - pixel)) ? asked : (count - pixel);
        const int repeats = (head & 128u) != 0u;
        at += packed ? 1ULL : 0ULL;
        for (embed_word put = 0u; put < run; put += 1u)
        {
            const embed_u32 word = number_at(file, at, each);
            const Color color =
                mapped ? targa_color(number_at(file, map + ((unsigned long long)word * map_each), map_each), map_bits)
                       : targa_color(word, bits);
            const embed_word row = (pixel + put) / width;
            image->pixels[((down ? row : (height - 1u - row)) * width) + ((pixel + put) % width)] = color;
            at += (!repeats || ((put + 1u) == run)) ? each : 0u;
        }
        pixel += run;
    }
    return image;
}

// ---- PCX ----

// The runs of the file from its head on as `size` bytes. A byte with its two high bits at 1 counts the next one, and
// each other byte is itself
static void paint_runs_read(const SimpleFile *file, unsigned char *made, unsigned long long size)
{
    unsigned long long at = PAINT_HEAD;
    unsigned long long put = 0ULL;
    while ((put < size) && (at < file->length))
    {
        const embed_u64 word = pixel_load(file->bytes, at);
        const embed_u64 counts = word & (word << 1u) & HIGH_BITS;
        const unsigned int plain = (counts != 0ULL) ? ((unsigned int)__builtin_ctzll(counts) / 8u) : 8u;
        if (plain != 0u)
        {
            pixel_store(made, put, word);
            put += plain;
            at += plain;
            continue;
        }
        // the lowest byte is the count and the next is the value
        const unsigned int run = (unsigned int)word & PAINT_RUN_MOST;
        EMBED_CALL(memor.set, MemoriaCfg, .dst = made + put, .val = (embed_u8)((word >> 8u) & 0xffULL), .bytes = run);
        put += run;
        at += 2ULL;
    }
}

static PixelPlain *paint_read(const SimpleFile *file)
{
    const unsigned int bits = number_at(file, 3ULL, 1u);
    const unsigned int planes = number_at(file, 65ULL, 1u);
    const unsigned int width = number_at(file, 8ULL, 2u) - number_at(file, 4ULL, 2u) + 1u;
    const unsigned int height = number_at(file, 10ULL, 2u) - number_at(file, 6ULL, 2u) + 1u;
    const unsigned int pitch = number_at(file, 66ULL, 2u);
    const int known = (number_at(file, 0ULL, 1u) == 10u) && (planes >= 1u) && (planes <= 4u) &&
                      ((bits == 8u) || (bits == 1u)) && (((unsigned long long)pitch * (8u / bits)) >= width);
    PixelPlain *const image = known ? pixel_plain_work(width, height) : EMBED_NULL;
    const unsigned long long size = (unsigned long long)pitch * planes * height;
    // a run at the end of the rows can pass them by its count, and a plain word by its 8 bytes
    unsigned char *const made = (image != EMBED_NULL) ? (unsigned char *)pixel_work(size + PAINT_RUN_MOST) : EMBED_NULL;
    embed_u32 *const lane = (made != EMBED_NULL)
                                ? (embed_u32 *)pixel_work((unsigned long long)width * EMBED_SIZEOF(embed_u32))
                                : EMBED_NULL;
    if (lane == EMBED_NULL)
    {
        pixel_cell_free(made);
        pixel_cell_free(image);
        return EMBED_NULL;
    }
    paint_runs_read(file, made, size);
    Color colors[PIXEL_COLORS] = {0u};
    const int mapped = (bits == 1u) || (planes < 3u);
    const int long_map = bits == 8u;
    if (mapped && (file->length > (PAINT_HEAD + PAINT_COLORS_BYTES)))
    {
        pixel_rgb_widened(colors, file->bytes + (long_map ? (file->length - PAINT_COLORS_BYTES) : 16ULL),
                          long_map ? PIXEL_COLORS : 16u);
    }
    else if (mapped)
    {
        pixel_rgb_widened(colors, file->bytes + 16ULL, 16u);
    }
    for (unsigned int y = 0u; y < height; y += 1u)
    {
        embed_u32 *const row = image->pixels + ((embed_word)y * width);
        for (unsigned int plane = 0u; plane < ((mapped && long_map) ? 1u : planes); plane += 1u)
        {
            pixel_bits_widened(lane, made + ((((unsigned long long)y * planes) + plane) * pitch), bits, width);
            // a file of colors has a plane for red, green and blue each, and the planes of bits begin at the lowest
            const unsigned int shift = mapped ? plane : ((plane < 3u) ? (16u - (8u * plane)) : 24u);
            for (unsigned int x = 0u; x < width; x += 1u)
            {
                row[x] |= lane[x] << shift;
            }
        }
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            row[x] = mapped ? colors[row[x]] : (row[x] | 0xff000000u);
        }
    }
    pixel_cell_free(lane);
    pixel_cell_free(made);
    return image;
}

// ---- QOI ----

// the place of a color in the table of QOI
static unsigned int quite_place(Color color)
{
    return ((RED_OF(color) * 3u) + (GREEN_OF(color) * 5u) + (BLUE_OF(color) * 7u) + (ALPHA_OF(color) * 11u)) %
           QUITE_PLACES;
}

static PixelPlain *quite_read(const SimpleFile *file)
{
    PixelPlain *const image =
        (pixel_marked(file->bytes, PIXEL_MARK_QOI) && (file->length > QUITE_HEAD))
            ? pixel_plain_work(pixel_turned_at(file->bytes, 4ULL), pixel_turned_at(file->bytes, 8ULL))
            : EMBED_NULL;
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    Color table[QUITE_PLACES] = {0u};
    Color color = 0xff000000u;
    unsigned long long at = QUITE_HEAD;
    const embed_word count = (embed_word)image->width * image->height;
    embed_word pixel = 0u;
    while ((pixel < count) && (at < file->length))
    {
        // the head and the 4 bytes after it are in one word
        const embed_u64 word = pixel_load(file->bytes, at);
        const unsigned int head = (unsigned int)(word & 0xffULL);
        const unsigned int next = (unsigned int)((word >> 8u) & 0xffULL);
        embed_word run = 1u;
        at += 1ULL;
        if (head >= 0xfeu)
        {
            const embed_u32 given = (embed_u32)(word >> 8u);
            const unsigned int alpha = (head == 0xffu) ? (given >> 24u) : ALPHA_OF(color);
            color = RGBA(given & 0xffu, (given >> 8u) & 0xffu, (given >> 16u) & 0xffu, alpha);
            at += (head == 0xffu) ? 4ULL : 3ULL;
        }
        else if (head < 0x40u)
        {
            color = table[head];
        }
        else if (head < 0x80u)
        {
            color = RGBA((RED_OF(color) + ((head >> 4u) & 3u) - 2u) & 0xffu,
                         (GREEN_OF(color) + ((head >> 2u) & 3u) - 2u) & 0xffu,
                         (BLUE_OF(color) + (head & 3u) - 2u) & 0xffu, ALPHA_OF(color));
        }
        else if (head < 0xc0u)
        {
            const unsigned int by = (head & 63u) - 32u;
            color = RGBA((RED_OF(color) + by - 8u + (next >> 4u)) & 0xffu, (GREEN_OF(color) + by) & 0xffu,
                         (BLUE_OF(color) + by - 8u + (next & 15u)) & 0xffu, ALPHA_OF(color));
            at += 1ULL;
        }
        else
        {
            run = (head & 63u) + 1u;
        }
        table[quite_place(color)] = color;
        run = (run < (count - pixel)) ? run : (count - pixel);
        for (embed_word put = 0u; put < run; put += 1u)
        {
            image->pixels[pixel + put] = (ALPHA_OF(color) != 0u) ? color : 0u;
        }
        pixel += run;
    }
    return image;
}

PixelSprite *pixel_simple_read(unsigned int type, const unsigned char *bytes, unsigned long long length)
{
    const SimpleFile file = {bytes, length};
    switch (type)
    {
    case PIXEL_TYPE_BMP:
        return pixel_marked(bytes, PIXEL_MARK_BMP)
                   ? sprite_of(bitmap_read(&file, BITMAP_HEAD, number_at(&file, 10ULL, 4u), 0))
                   : EMBED_NULL;
    case PIXEL_TYPE_TGA:
        return sprite_of(targa_read(&file));
    case PIXEL_TYPE_PCX:
        return sprite_of(paint_read(&file));
    case PIXEL_TYPE_QOI:
        return sprite_of(quite_read(&file));
    case PIXEL_TYPE_ICO:
        return sprite_of(icon_read(&file));
    default:
        return EMBED_NULL;
    }
}

// ---- the write ----

// The rows of the image as blue, green, red and alpha, from the foot up where `up` is 1. 1, or 0 with no cell
static int rows_put(Reddo2dShadow *out, const PixelPlain *image, int up)
{
    const unsigned long long bytes = (unsigned long long)image->width * EMBED_SIZEOF(embed_u32);
    char *const row = (char *)pixel_work(bytes);
    for (unsigned int y = 0u; (row != EMBED_NULL) && (y < image->height); y += 1u)
    {
        const unsigned int from = up ? (image->height - 1u - y) : y;
        pixel_words_narrowed(row, image->pixels + ((embed_word)from * image->width), image->width);
        (void)mmgr_line_put_n(&out->line, row, bytes);
    }
    const int put = row != EMBED_NULL;
    pixel_cell_free(row);
    return put;
}

static int bitmap_put(Reddo2dShadow *out, const PixelPlain *image)
{
    // the head has the bytes of the file in 32 bits, and an export at a large scale can go past them
    if (((unsigned long long)image->width * image->height) > PIXEL_PIXELS)
    {
        return 0;
    }
    const unsigned int bytes = image->width * image->height * 4u;
    // the header of the version 4, whose masks say that the pixels have an alpha
    mmgr_line_put(&out->line, pixel_word(PIXEL_WORDS_MARK, PIXEL_MARK_BMP));
    const embed_u32 head[] = {BITMAP_HEAD_V4 + bytes,
                              0u,
                              BITMAP_HEAD_V4,
                              108u,
                              image->width,
                              image->height,
                              0x00200001u,
                              BITMAP_MASKS,
                              bytes,
                              2835u,
                              2835u,
                              0u,
                              0u,
                              0x00ff0000u,
                              0x0000ff00u,
                              0x000000ffu,
                              0xff000000u,
                              BITMAP_SRGB};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(head) / EMBED_SIZEOF(head[0])); at += 1u)
    {
        pixel_number_put(out, head[at], 4u);
    }
    // the ends of the colors and their gammas, which the sRGB of the head leaves out
    pixel_zeros_put(out, 48u);
    return rows_put(out, image, 1);
}

static int targa_put(Reddo2dShadow *out, const PixelPlain *image)
{
    if ((image->width > PIXEL_SIDE) || (image->height > PIXEL_SIDE))
    {
        return 0;
    }
    pixel_number_put(out, 0x00020000u, 8u);
    pixel_number_put(out, 0u, 4u);
    pixel_number_put(out, image->width, 2u);
    pixel_number_put(out, image->height, 2u);
    // 32 bits a pixel, 8 of them alpha, from the top down
    pixel_number_put(out, 0x2820u, 2u);
    return rows_put(out, image, 0);
}

static void paint_row_put(Reddo2dShadow *out, const embed_u32 *row, unsigned int width, unsigned int pitch,
                          unsigned int shift)
{
    unsigned int x = 0u;
    while (x < pitch)
    {
        // the pixel past an odd width is black
        const unsigned int value = (x < width) ? ((row[x] >> shift) & 0xffu) : 0u;
        unsigned int run = 1u;
        while (((x + run) < pitch) && (run < PAINT_RUN_MOST) &&
               ((((x + run) < width) ? ((row[x + run] >> shift) & 0xffu) : 0u) == value))
        {
            run += 1u;
        }
        const int counted = (run > 1u) || (value >= PAINT_RUN);
        pixel_number_put(out, counted ? ((value << 8u) | PAINT_RUN | run) : value, counted ? 2u : 1u);
        x += run;
    }
}

static int paint_put(Reddo2dShadow *out, const PixelPlain *image)
{
    const unsigned int pitch = (image->width + 1u) & ~1u;
    // the pitch is an even number, and its two bytes hold no 65536
    if ((pitch > PIXEL_SIDE) || (image->height > PIXEL_SIDE))
    {
        return 0;
    }
    pixel_number_put(out, 0x0801050au, 8u);
    pixel_number_put(out, image->width - 1u, 2u);
    pixel_number_put(out, image->height - 1u, 2u);
    pixel_number_put(out, 0x00480048u, 4u);
    pixel_zeros_put(out, 49u);
    pixel_number_put(out, 3u, 1u);
    pixel_number_put(out, pitch, 2u);
    pixel_number_put(out, 1u, 2u);
    pixel_zeros_put(out, 58u);
    for (unsigned int y = 0u; y < image->height; y += 1u)
    {
        for (unsigned int plane = 0u; plane < 3u; plane += 1u)
        {
            paint_row_put(out, image->pixels + ((embed_word)y * image->width), image->width, pitch, 16u - (8u * plane));
        }
    }
    return 1;
}

// the op of a color after the color `last`, with its bytes in a word and their count in `width`
static embed_u64 quite_op(const Color *table, Color color, Color last, unsigned int *width)
{
    const unsigned int place = quite_place(color);
    const unsigned int red = (RED_OF(color) - RED_OF(last) + 2u) & 0xffu;
    const unsigned int green = (GREEN_OF(color) - GREEN_OF(last) + 2u) & 0xffu;
    const unsigned int blue = (BLUE_OF(color) - BLUE_OF(last) + 2u) & 0xffu;
    const int same = ALPHA_OF(color) == ALPHA_OF(last);
    *width = 1u;
    if (table[place] == color)
    {
        return place;
    }
    if (same && (red < 4u) && (green < 4u) && (blue < 4u))
    {
        return 0x40u | (red << 4u) | (green << 2u) | blue;
    }
    *width = same ? 4u : 5u;
    return (same ? 0xfeULL : 0xffULL) | ((embed_u64)RED_OF(color) << 8u) | ((embed_u64)GREEN_OF(color) << 16u) |
           ((embed_u64)BLUE_OF(color) << 24u) | ((embed_u64)ALPHA_OF(color) << 32u);
}

static int quite_put(Reddo2dShadow *out, const PixelPlain *image)
{
    unsigned char sides[16] = {0u};
    mmgr_line_put(&out->line, pixel_word(PIXEL_WORDS_MARK, PIXEL_MARK_QOI));
    pixel_turned_store(sides, 0ULL, image->width);
    pixel_turned_store(sides, 4ULL, image->height);
    (void)mmgr_line_put_n(&out->line, (const char *)sides, 8u);
    pixel_number_put(out, 4u, 2u);
    Color table[QUITE_PLACES] = {0u};
    Color last = 0xff000000u;
    unsigned int run = 0u;
    const embed_word count = (embed_word)image->width * image->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const Color color = image->pixels[at];
        run += (color == last) ? 1u : 0u;
        if ((run != 0u) && ((color != last) || (run == QUITE_RUN_MOST) || ((at + 1u) == count)))
        {
            pixel_number_put(out, 0xc0u | (run - 1u), 1u);
            run = 0u;
        }
        if (color != last)
        {
            unsigned int width = 0u;
            const embed_u64 op = quite_op(table, color, last, &width);
            pixel_number_put(out, op, width);
            table[quite_place(color)] = color;
            last = color;
        }
    }
    // the end is 7 bytes of 0 and one of 1
    pixel_number_put(out, 1ULL << 56u, 8u);
    return 1;
}

int pixel_simple_written(unsigned int type, const PixelPlain *image, Reddo2dShadow *out)
{
    switch (type)
    {
    case PIXEL_TYPE_BMP:
        return bitmap_put(out, image);
    case PIXEL_TYPE_TGA:
        return targa_put(out, image);
    case PIXEL_TYPE_PCX:
        return paint_put(out, image);
    case PIXEL_TYPE_QOI:
        return quite_put(out, image);
    default:
        return 0;
    }
}

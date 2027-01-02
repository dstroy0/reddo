// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_motion.c: the read of an animated GIF, and the FLI and FLC files of Autodesk Animator. Each frame of these
// files changes the picture of the frame before it. The sprite takes the whole picture of each frame
#include "pixel.h"

#include "memoria_operor/memoria_operor.h"

// the codes of the LZW of a GIF, and the widths of a code
#define GIF_CODES 4096u
#define GIF_WIDTH_MOST 12u
#define GIF_LISTED 0x80u
#define GIF_WOVEN 0x40u
#define GIF_EXTENSION 0x21u
#define GIF_CONTROL 0xf9u
#define GIF_IMAGE 0x2cu

// a walk over the bytes of a file, which gives 0 past its end
typedef struct
{
    const unsigned char *bytes;
    unsigned long long length;
    unsigned long long at;
} MotionWalk;

// the next number of `width` bytes, 4 at most
static unsigned int number_next(MotionWalk *walk, unsigned int width)
{
    const unsigned int value = (unsigned int)pixel_number_at(walk->bytes, walk->length, walk->at, width);
    walk->at += width;
    return value;
}

// whether the next `count` bytes are in the file
static int walk_has(const MotionWalk *walk, unsigned long long count)
{
    return (walk->at + count) <= walk->length;
}

int pixel_frame_kept(PixelSprite *sprite, unsigned int frame, const PixelPlain *shown)
{
    const embed_u32 clear = pixel_clear_word(sprite);
    PixelImage *const image = pixel_plain_filed(shown, clear);
    if (image == EMBED_NULL)
    {
        return 0;
    }
    const Rect box = pixel_image_bounds(image, clear);
    if (box.width == 0)
    {
        pixel_image_free(image);
        return 1;
    }
    PixelImage *const part = pixel_image_part(image, box, clear);
    pixel_image_free(image);
    if (part == EMBED_NULL)
    {
        return 0;
    }
    pixel_cel_put(sprite, 0u, frame, part, box.x, box.y);
    return 1;
}

// ---- GIF ----

static void blocks_passed(MotionWalk *walk)
{
    unsigned int size = number_next(walk, 1u);
    while ((size != 0u) && (walk->at < walk->length))
    {
        walk->at += size;
        size = number_next(walk, 1u);
    }
}

// the images of the file counted
static unsigned int gif_frames(MotionWalk walk)
{
    unsigned int count = 0u;
    unsigned int kind = number_next(&walk, 1u);
    while (((kind == GIF_EXTENSION) || (kind == GIF_IMAGE)) && (walk.at < walk.length))
    {
        walk.at += (kind == GIF_IMAGE) ? 8ULL : 0ULL;
        // the flags of an image, or the label of an extension
        const unsigned int flags = number_next(&walk, 1u);
        if (kind == GIF_IMAGE)
        {
            walk.at += ((flags & GIF_LISTED) != 0u) ? (3ULL << ((flags & 7u) + 1u)) : 0ULL;
            walk.at += 1ULL;
            count += 1u;
        }
        blocks_passed(&walk);
        kind = number_next(&walk, 1u);
    }
    return count;
}

// The text of each code of the LZW: its place in the bytes that the read made before it, and its length. The text of a
// new code is that of the code before it with one more byte, and that byte came next. Thus no text needs a copy of its
// own
typedef struct
{
    unsigned long long place[GIF_CODES];
    unsigned int length[GIF_CODES];
} GifTable;

// the blocks of the next image as one run of bytes, whose cell the caller frees, with its size in `size`
static unsigned char *gif_blocks_read(MotionWalk *walk, unsigned long long *size)
{
    MotionWalk ahead = *walk;
    blocks_passed(&ahead);
    unsigned char *const made = (unsigned char *)pixel_work(ahead.at - walk->at);
    *size = 0ULL;
    unsigned int block = number_next(walk, 1u);
    while ((made != EMBED_NULL) && (block != 0u) && walk_has(walk, block))
    {
        pixel_copy(made + *size, walk->bytes + walk->at, block);
        *size += block;
        walk->at += block;
        block = number_next(walk, 1u);
    }
    *walk = ahead;
    return made;
}

// The places of the palette of an image, `count` of them, into `out`, which has GIF_CODES more bytes for the last text
static void gif_places_read(MotionWalk *walk, GifTable *table, unsigned char *out, unsigned long long count)
{
    const unsigned int least = number_next(walk, 1u);
    // a code has GIF_WIDTH_MOST bits at most, and the codes of the marks need one bit more than those of the places
    const unsigned int size = (least < 2u) ? 2u : ((least >= GIF_WIDTH_MOST) ? (GIF_WIDTH_MOST - 1u) : least);
    const unsigned int clear = 1u << size;
    unsigned long long bytes = 0ULL;
    unsigned char *const packed = gif_blocks_read(walk, &bytes);
    unsigned int width = size + 1u;
    unsigned int next = clear + 2u;
    unsigned int old = GIF_CODES;
    unsigned long long old_place = 0ULL;
    unsigned int old_length = 0u;
    unsigned long long put = 0ULL;
    unsigned long long bit = 0ULL;
    while ((packed != EMBED_NULL) && (put < count) && ((bit + width) <= (8ULL * bytes)))
    {
        // a code and the bits before it in its first byte are below 64 bits
        const unsigned int code = (unsigned int)(pixel_load(packed, bit / 8ULL) >> (bit % 8ULL)) & ((1u << width) - 1u);
        bit += width;
        if (code == clear)
        {
            width = size + 1u;
            next = clear + 2u;
            old = GIF_CODES;
            continue;
        }
        if ((code == (clear + 1u)) || (code > next) || ((code == next) && (old == GIF_CODES)))
        {
            break;
        }
        if ((old != GIF_CODES) && (next < GIF_CODES))
        {
            // the byte after the text of the code before is the first byte of this text
            table->place[next] = old_place;
            table->length[next] = old_length + 1u;
        }
        const unsigned int length = (code < clear) ? 1u : table->length[code];
        if (code < clear)
        {
            // a palette has 256 colors at most, and a place past them takes the last one
            out[put] = (unsigned char)((code < 256u) ? code : 255u);
        }
        else
        {
            // The text of the newest code ends at the first byte of itself. A copy of the others comes first, and that
            // byte is then there
            pixel_copy(out + put, out + table->place[code], length - 1u);
            out[put + length - 1u] = out[table->place[code] + length - 1u];
        }
        if ((old != GIF_CODES) && (next < GIF_CODES))
        {
            next += 1u;
            width += ((next == (1u << width)) && (width < GIF_WIDTH_MOST)) ? 1u : 0u;
        }
        old = code;
        old_place = put;
        old_length = length;
        put += length;
    }
    pixel_cell_free(packed);
}

// the row of the image that the row `row` of an interlaced file is
static unsigned int gif_row(unsigned int row, unsigned int height)
{
    unsigned int rest = row;
    static const unsigned int s_first[4] = {0u, 4u, 2u, 1u};
    static const unsigned int s_step[4] = {8u, 8u, 4u, 2u};
    for (unsigned int pass = 0u; pass < 4u; pass += 1u)
    {
        const unsigned int rows =
            (height > s_first[pass]) ? ((height - s_first[pass] + s_step[pass] - 1u) / s_step[pass]) : 0u;
        if (rest < rows)
        {
            return s_first[pass] + (rest * s_step[pass]);
        }
        rest -= rows;
    }
    return height;
}

static void gif_colors_read(MotionWalk *walk, Color *palette, unsigned int count)
{
    if (walk_has(walk, 3ULL * count))
    {
        pixel_rgb_widened(palette, walk->bytes + walk->at, count);
    }
    walk->at += 3ULL * count;
}

// an image of the file: its box, whether its rows are woven, its colors, and the place of the clear one
typedef struct
{
    unsigned int left;
    unsigned int top;
    unsigned int width;
    unsigned int height;
    int woven;
    const Color *colors;
    unsigned int clear;
} GifImage;

// The image that is next in `walk` drawn over the picture `shown`. 1, or 0 with no cell
static int gif_image_read(MotionWalk *walk, GifTable *table, const GifImage *image, PixelPlain *shown)
{
    const unsigned long long count = (unsigned long long)image->width * image->height;
    unsigned char *const places = (unsigned char *)pixel_work(count + GIF_CODES);
    embed_u32 *const lane = (embed_u32 *)pixel_work((unsigned long long)image->width * EMBED_SIZEOF(embed_u32));
    const int whole = (places != EMBED_NULL) && (lane != EMBED_NULL);
    if (whole)
    {
        gif_places_read(walk, table, places, count);
    }
    const unsigned int room = (image->left < shown->width) ? (shown->width - image->left) : 0u;
    const unsigned int across = (image->width < room) ? image->width : room;
    for (unsigned int row = 0u; whole && (row < image->height); row += 1u)
    {
        const unsigned int y = image->top + (image->woven ? gif_row(row, image->height) : row);
        if (y >= shown->height)
        {
            continue;
        }
        embed_u32 *const to = shown->pixels + ((embed_word)y * shown->width) + image->left;
        pixel_lanes_widened(lane, places + ((unsigned long long)row * image->width), across);
        for (unsigned int x = 0u; x < across; x += 1u)
        {
            to[x] = (lane[x] != image->clear) ? image->colors[lane[x]] : to[x];
        }
    }
    pixel_cell_free(places);
    pixel_cell_free(lane);
    return whole;
}

// the box of the image made clear again
static void gif_box_cleared(const GifImage *image, PixelPlain *shown)
{
    for (unsigned int y = image->top; (y < (image->top + image->height)) && (y < shown->height); y += 1u)
    {
        for (unsigned int x = image->left; (x < (image->left + image->width)) && (x < shown->width); x += 1u)
        {
            shown->pixels[((embed_word)y * shown->width) + x] = 0u;
        }
    }
}

PixelSprite *pixel_gif_read(const unsigned char *bytes, unsigned long long length)
{
    if (!pixel_marked(bytes, PIXEL_MARK_GIF) || (length < 13ULL))
    {
        return EMBED_NULL;
    }
    MotionWalk walk = {bytes, length, 6ULL};
    const unsigned int width = number_next(&walk, 2u);
    const unsigned int height = number_next(&walk, 2u);
    const unsigned int flags = number_next(&walk, 1u);
    walk.at += 2ULL;
    Color global[PIXEL_COLORS] = {0u};
    Color local[PIXEL_COLORS] = {0u};
    gif_colors_read(&walk, global, ((flags & GIF_LISTED) != 0u) ? (2u << (flags & 7u)) : 0u);
    const unsigned int frames = gif_frames(walk);
    PixelSprite *const sprite = (frames != 0u) ? pixel_sprite_plain(width, height, PIXEL_RGB, frames) : EMBED_NULL;
    PixelPlain *const shown = pixel_plain_work(width, height);
    PixelPlain *const before = pixel_plain_work(width, height);
    GifTable *const table = (GifTable *)pixel_work(EMBED_SIZEOF(GifTable));
    int whole = (sprite != EMBED_NULL) && (shown != EMBED_NULL) && (before != EMBED_NULL) && (table != EMBED_NULL);
    const unsigned long long picture = (unsigned long long)width * height * EMBED_SIZEOF(embed_u32);
    unsigned int delay = 10u;
    unsigned int dispose = 0u;
    unsigned int clear = PIXEL_COLORS;
    unsigned int frame = 0u;
    while (whole && (frame < frames))
    {
        if (number_next(&walk, 1u) == GIF_EXTENSION)
        {
            if (number_next(&walk, 1u) == GIF_CONTROL)
            {
                // after the size of the block come the flags, the delay in 2 bytes, and the clear place
                const unsigned int control = (unsigned int)pixel_number_at(bytes, length, walk.at + 1ULL, 4u);
                delay = (control >> 8u) & 0xffffu;
                dispose = (control >> 2u) & 7u;
                clear = ((control & 1u) != 0u) ? (control >> 24u) : PIXEL_COLORS;
            }
            blocks_passed(&walk);
            continue;
        }
        GifImage image = {.colors = global, .clear = clear};
        image.left = number_next(&walk, 2u);
        image.top = number_next(&walk, 2u);
        image.width = number_next(&walk, 2u);
        image.height = number_next(&walk, 2u);
        const unsigned int how = number_next(&walk, 1u);
        image.woven = (how & GIF_WOVEN) != 0u;
        if ((how & GIF_LISTED) != 0u)
        {
            gif_colors_read(&walk, local, 2u << (how & 7u));
            image.colors = local;
        }
        pixel_copy(before->pixels, shown->pixels, picture);
        whole = gif_image_read(&walk, table, &image, shown) && pixel_frame_kept(sprite, frame, shown);
        pixel_duration_put(sprite, frame, (delay != 0u) ? (delay * 10u) : 100u);
        if (dispose == 2u)
        {
            gif_box_cleared(&image, shown);
        }
        else if (dispose == 3u)
        {
            pixel_copy(shown->pixels, before->pixels, picture);
        }
        frame += 1u;
        dispose = 0u;
        clear = PIXEL_COLORS;
    }
    pixel_cell_free(shown);
    pixel_cell_free(before);
    pixel_cell_free(table);
    if (!whole)
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    return sprite;
}

// ---- FLI and FLC ----

#define FLI_COLOR_256 4u
#define FLI_SHORT 7u
#define FLI_COLOR_64 11u
#define FLI_LINES 12u
#define FLI_BLACK 13u
#define FLI_RUNS 15u
#define FLI_COPY 16u
// the marks of a file of each kind and of a frame, and the bytes of the head
#define FLI_MARK 0xaf11u
#define FLC_MARK 0xaf12u
#define FLI_FRAME_MARK 0xf1fau
#define FLI_HEAD 128u

static void fli_colors(MotionWalk *walk, PixelSprite *sprite, int short_range)
{
    const unsigned int packets = number_next(walk, 2u);
    unsigned int at = 0u;
    for (unsigned int packet = 0u; packet < packets; packet += 1u)
    {
        at += number_next(walk, 1u);
        const unsigned int counted = number_next(walk, 1u);
        const unsigned int count = (counted != 0u) ? counted : PIXEL_COLORS;
        const unsigned int room = (at < PIXEL_COLORS) ? (PIXEL_COLORS - at) : 0u;
        const unsigned int put = walk_has(walk, 3ULL * count) ? ((count < room) ? count : room) : 0u;
        pixel_rgb_widened(sprite->palette + at, walk->bytes + walk->at, put);
        for (unsigned int color = at; short_range && (color < (at + put)); color += 1u)
        {
            // a part of 6 bits becomes one of 8
            sprite->palette[color] = 0xff000000u | ((sprite->palette[color] & 0x003f3f3fu) << 2u);
        }
        walk->at += 3ULL * count;
        at += count;
    }
}

// A line of runs from x on. A count from 128 repeats `each` bytes, and a lower one gives that many. `turned` is 1 where
// the counts have the other sense. The answer is the x after it
static unsigned int fli_run(MotionWalk *walk, PixelPlain *shown, unsigned int x, unsigned int y, unsigned int each,
                            int turned)
{
    const unsigned int head = number_next(walk, 1u);
    const int repeats = (head >= 128u) != turned;
    const unsigned int count = ((head >= 128u) ? (256u - head) : head) * each;
    const unsigned int room = ((x < shown->width) && (y < shown->height)) ? (shown->width - x) : 0u;
    const unsigned int put = (count < room) ? count : room;
    embed_u32 *const to = (put != 0u) ? (shown->pixels + ((embed_word)y * shown->width) + x) : EMBED_NULL;
    if (repeats)
    {
        const unsigned int held = number_next(walk, each);
        for (unsigned int at = 0u; at < put; at += 1u)
        {
            to[at] = (held >> (8u * (at % each))) & 0xffu;
        }
        return x + count;
    }
    pixel_lanes_widened(to, walk->bytes + walk->at, walk_has(walk, count) ? put : 0u);
    walk->at += count;
    return x + count;
}

static void fli_chunk(MotionWalk *walk, PixelSprite *sprite, PixelPlain *shown, unsigned int type)
{
    if ((type == FLI_COLOR_256) || (type == FLI_COLOR_64))
    {
        fli_colors(walk, sprite, type == FLI_COLOR_64);
        return;
    }
    const embed_word count = (embed_word)shown->width * shown->height;
    if (type == FLI_BLACK)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = shown->pixels, .val = 0, .bytes = count * EMBED_SIZEOF(embed_u32));
        return;
    }
    if (type == FLI_COPY)
    {
        pixel_lanes_widened(shown->pixels, walk->bytes + walk->at, walk_has(walk, count) ? count : 0u);
        return;
    }
    if (type == FLI_RUNS)
    {
        for (unsigned int y = 0u; y < shown->height; y += 1u)
        {
            (void)number_next(walk, 1u);
            unsigned int x = 0u;
            while ((x < shown->width) && (walk->at < walk->length))
            {
                x = fli_run(walk, shown, x, y, 1u, 1);
            }
        }
        return;
    }
    if (type == FLI_LINES)
    {
        const unsigned int first = number_next(walk, 2u);
        const unsigned int lines = number_next(walk, 2u);
        for (unsigned int line = 0u; line < lines; line += 1u)
        {
            const unsigned int packets = number_next(walk, 1u);
            unsigned int x = 0u;
            for (unsigned int packet = 0u; packet < packets; packet += 1u)
            {
                x += number_next(walk, 1u);
                x = fli_run(walk, shown, x, first + line, 1u, 0);
            }
        }
        return;
    }
    if (type == FLI_SHORT)
    {
        const unsigned int lines = number_next(walk, 2u);
        unsigned int y = 0u;
        for (unsigned int line = 0u; (line < lines) && (walk->at < walk->length);)
        {
            const unsigned int order = number_next(walk, 2u);
            if ((order & 0xc000u) == 0xc000u)
            {
                y += 0x10000u - order;
                continue;
            }
            if ((order & 0xc000u) == 0x8000u)
            {
                if (y < shown->height)
                {
                    shown->pixels[(((embed_word)y + 1u) * shown->width) - 1u] = order & 0xffu;
                }
                continue;
            }
            unsigned int x = 0u;
            for (unsigned int packet = 0u; packet < order; packet += 1u)
            {
                x += number_next(walk, 1u);
                x = fli_run(walk, shown, x, y, 2u, 0);
            }
            y += 1u;
            line += 1u;
        }
    }
}

PixelSprite *pixel_fli_read(const unsigned char *bytes, unsigned long long length)
{
    MotionWalk walk = {bytes, length, 4ULL};
    const unsigned int magic = number_next(&walk, 2u);
    const unsigned int frames = number_next(&walk, 2u);
    const unsigned int width = number_next(&walk, 2u);
    const unsigned int height = number_next(&walk, 2u);
    walk.at += 4ULL;
    const unsigned int speed = number_next(&walk, 4u);
    const int known = ((magic == FLI_MARK) || (magic == FLC_MARK)) && (frames != 0u);
    PixelSprite *const sprite = known ? pixel_sprite_plain(width, height, PIXEL_RGB, frames) : EMBED_NULL;
    PixelPlain *const shown = pixel_plain_work(width, height);
    PixelPlain *const colors = pixel_plain_work(width, height);
    int whole = (sprite != EMBED_NULL) && (shown != EMBED_NULL) && (colors != EMBED_NULL);
    walk.at = FLI_HEAD;
    for (unsigned int frame = 0u; whole && (frame < frames) && (walk.at < walk.length);)
    {
        const unsigned long long start = walk.at;
        const unsigned int size = number_next(&walk, 4u);
        const unsigned int type = number_next(&walk, 2u);
        const unsigned int chunks = number_next(&walk, 2u);
        walk.at += 8ULL;
        for (unsigned int chunk = 0u; (type == FLI_FRAME_MARK) && (chunk < chunks); chunk += 1u)
        {
            const unsigned long long from = walk.at;
            const unsigned int chunk_size = number_next(&walk, 4u);
            fli_chunk(&walk, sprite, shown, number_next(&walk, 2u));
            walk.at = from + ((chunk_size >= 6u) ? chunk_size : 6u);
        }
        walk.at = start + ((size >= 16u) ? size : 16u);
        if (type != FLI_FRAME_MARK)
        {
            continue;
        }
        // The palette can change with each frame, and thus the sprite takes colors
        for (embed_word at = 0u; at < ((embed_word)width * height); at += 1u)
        {
            colors->pixels[at] = sprite->palette[shown->pixels[at]] | 0xff000000u;
        }
        whole = pixel_frame_kept(sprite, frame, colors);
        // an FLI counts the time in 70ths of a second, and an FLC in thousandths
        const unsigned int duration = (magic == FLI_MARK) ? ((speed * 1000u) / 70u) : speed;
        pixel_duration_put(sprite, frame, (duration != 0u) ? duration : 14u);
        frame += 1u;
    }
    pixel_cell_free(shown);
    pixel_cell_free(colors);
    if (!whole)
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    sprite->colors = PIXEL_COLORS;
    return sprite;
}

// the row of places as runs of FLI: a count of one repeated byte
static void fli_row_put(Reddo2dShadow *out, const embed_u32 *row, unsigned int width)
{
    pixel_number_put(out, 0u, 1u);
    unsigned int x = 0u;
    while (x < width)
    {
        unsigned int run = 1u;
        while (((x + run) < width) && (run < 127u) && (row[x + run] == row[x]))
        {
            run += 1u;
        }
        pixel_number_put(out, run | (row[x] << 8u), 2u);
        x += run;
    }
}

// The frame `frame` of the sprite in places of its palette, with its colors before the first. 1, or 0 with no cell
static int fli_frame_put(Reddo2dShadow *out, const PixelSprite *indexed, const PixelExport *how, unsigned int frame)
{
    PixelPlain *const sized = pixel_frame_plain(indexed, PIXEL_NONE, frame, how->scale);
    if (sized == EMBED_NULL)
    {
        return 0;
    }
    const embed_word count = (embed_word)sized->width * sized->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        sized->pixels[at] = pixel_color_word(indexed, sized->pixels[at]);
    }
    const unsigned long long start = reddo2d_shadow_size(out);
    const int colors = frame == how->from;
    pixel_number_put(out, 0u, 4u);
    pixel_number_put(out, FLI_FRAME_MARK, 2u);
    pixel_number_put(out, colors ? 2u : 1u, 2u);
    pixel_number_put(out, 0u, 8u);
    if (colors)
    {
        pixel_number_put(out, 6u + 4u + (3u * PIXEL_COLORS), 4u);
        pixel_number_put(out, FLI_COLOR_256, 2u);
        // one packet that skips no color and has 256
        pixel_number_put(out, 1u, 4u);
        for (unsigned int at = 0u; at < PIXEL_COLORS; at += 1u)
        {
            const Color color = (at < indexed->colors) ? indexed->palette[at] : 0u;
            pixel_number_put(out, RED_OF(color) | (GREEN_OF(color) << 8u) | (BLUE_OF(color) << 16u), 3u);
        }
    }
    const unsigned long long chunk = reddo2d_shadow_size(out);
    pixel_number_put(out, 0u, 4u);
    pixel_number_put(out, FLI_RUNS, 2u);
    for (unsigned int y = 0u; y < sized->height; y += 1u)
    {
        fli_row_put(out, sized->pixels + ((embed_word)y * sized->width), sized->width);
    }
    pixel_cell_free(sized);
    return pixel_number_set(out, chunk, reddo2d_shadow_size(out) - chunk, 4u) &&
           pixel_number_set(out, start, reddo2d_shadow_size(out) - start, 4u);
}

int pixel_fli_written(const PixelSprite *sprite, const PixelExport *how, Reddo2dShadow *out)
{
    if (((sprite->width * how->scale) > PIXEL_SIDE) || ((sprite->height * how->scale) > PIXEL_SIDE))
    {
        return 0;
    }
    // a file has places of a palette, and thus a copy of the sprite goes to that mode
    PixelSprite *const indexed = pixel_sprite_copied(sprite);
    int whole = (indexed != EMBED_NULL) && pixel_mode_changed(indexed, PIXEL_INDEXED, PIXEL_DITHER_NONE, PIXEL_COLORS);
    pixel_number_put(out, 0u, 4u);
    pixel_number_put(out, FLC_MARK, 2u);
    pixel_number_put(out, how->to - how->from + 1u, 2u);
    pixel_number_put(out, sprite->width * how->scale, 2u);
    pixel_number_put(out, sprite->height * how->scale, 2u);
    // 8 bits a pixel, and the flags of a whole file
    pixel_number_put(out, 0x00030008u, 4u);
    pixel_number_put(out, pixel_duration(sprite, how->from), 4u);
    pixel_zeros_put(out, 60u);
    // the place of the first frame, and the rest of the 128 bytes of the head
    pixel_number_put(out, FLI_HEAD, 4u);
    pixel_zeros_put(out, 44u);
    for (unsigned int frame = how->from; whole && (frame <= how->to); frame += 1u)
    {
        whole = fli_frame_put(out, indexed, how, frame);
    }
    pixel_sprite_free(indexed);
    return whole && pixel_number_set(out, 0ULL, reddo2d_shadow_size(out), 4u);
}

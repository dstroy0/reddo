// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_apng.c: the read of an animated PNG, section 11.3.6 of the third edition of the PNG standard. The pixels of a
// frame are those of a PNG with the size of the frame. The read thus makes such a file of each frame, and the decoder
// of PNG files reads it. The sprite takes the whole picture of each frame
#include "pixel.h"

#include "codecs/zip/zip.h"
#include "formats/png/png.h"

// the types of the chunks as big endian numbers
#define CHUNK_IHDR 0x49484452u
#define CHUNK_IDAT 0x49444154u
#define CHUNK_IEND 0x49454e44u
#define CHUNK_ACTL 0x6163544cu
#define CHUNK_FCTL 0x6663544cu
#define CHUNK_FDAT 0x66644154u

// the bytes of the signature, of the length and the type of a chunk, of its sum, and of the data of three chunks
#define SIGNATURE_BYTES 8ULL
#define CHUNK_HEAD 8ULL
#define CHUNK_SUM 4ULL
#define IHDR_BYTES 13ULL
#define ACTL_BYTES 8ULL
#define FCTL_BYTES 26ULL
// the bytes of the number that stands before the pixels of an fdAT chunk
#define FDAT_NUMBER 4ULL
// more bytes than the file of a frame has past those of the whole file: its head and its end
#define FRAME_MORE 64ULL

#define DISPOSE_CLEAR 1u
#define DISPOSE_BACK 2u
#define BLEND_OVER 1u

// a chunk of the file: its type, and the place and the count of its data
typedef struct
{
    const unsigned char *bytes;
    unsigned long long length;
    unsigned long long next;
    embed_u32 kind;
    unsigned long long data;
    unsigned long long size;
} ApngWalk;

// the box, the time and the two operations of an fcTL chunk
typedef struct
{
    unsigned int left;
    unsigned int top;
    unsigned int width;
    unsigned int height;
    unsigned int duration;
    unsigned int dispose;
    unsigned int blend;
} ApngFrame;

// the file of one frame as the read makes it
typedef struct
{
    unsigned char *cell;
    unsigned long long size;
    unsigned long long data;
} ApngFile;

// the next chunk of the walk, or 0 past the last one that is whole
static int chunk_next(ApngWalk *walk)
{
    if ((walk->next + CHUNK_HEAD + CHUNK_SUM) > walk->length)
    {
        return 0;
    }
    walk->size = pixel_turned_at(walk->bytes, walk->next);
    walk->kind = pixel_turned_at(walk->bytes, walk->next + 4ULL);
    walk->data = walk->next + CHUNK_HEAD;
    walk->next = walk->data + walk->size + CHUNK_SUM;
    return walk->next <= walk->length;
}

static ApngWalk walk_begun(const unsigned char *bytes, unsigned long long length)
{
    return (ApngWalk){.bytes = bytes, .length = length, .next = SIGNATURE_BYTES};
}

// The frames of the file, or 0 for a file with no animation. A wrong sum, or a count apart from that of the acTL chunk,
// is an error in the standard
static unsigned int frames_counted(const unsigned char *bytes, unsigned long long length)
{
    ApngWalk walk = walk_begun(bytes, length);
    unsigned int wanted = 0u;
    unsigned int count = 0u;
    while (chunk_next(&walk))
    {
        // the sum is over the type and the data, and is 32 bits wide
        if ((embed_u32)zip_crc32(bytes + walk.data - 4ULL, walk.size + 4ULL) !=
            pixel_turned_at(bytes, walk.data + walk.size))
        {
            return 0u;
        }
        if ((walk.kind == CHUNK_ACTL) && (walk.size == ACTL_BYTES))
        {
            wanted = pixel_turned_at(bytes, walk.data);
        }
        count += ((walk.kind == CHUNK_FCTL) && (walk.size == FCTL_BYTES)) ? 1u : 0u;
        if (walk.kind == CHUNK_IEND)
        {
            return (count == wanted) ? count : 0u;
        }
    }
    return 0u;
}

static ApngFrame frame_read(const unsigned char *bytes, unsigned long long at)
{
    // after the number of the chunk come the size, the place, the delay as a fraction of a second, and the operations
    const embed_u32 delay = pixel_turned_at(bytes, at + 20ULL);
    const unsigned int over = delay & 0xffffu;
    const unsigned int part = (over != 0u) ? over : 100u;
    const unsigned int duration = (((delay >> 16u) * 1000u) + (part / 2u)) / part;
    return (ApngFrame){.width = pixel_turned_at(bytes, at + 4ULL),
                       .height = pixel_turned_at(bytes, at + 8ULL),
                       .left = pixel_turned_at(bytes, at + 12ULL),
                       .top = pixel_turned_at(bytes, at + 16ULL),
                       .duration = (duration != 0u) ? duration : 1u,
                       .dispose = bytes[at + 24ULL],
                       .blend = bytes[at + 25ULL]};
}

// one chunk of the type `kind` at the end of the file of a frame
static void chunk_put(ApngFile *file, embed_u32 kind, const unsigned char *data, unsigned long long size)
{
    unsigned char *const to = file->cell + file->size;
    // a chunk of the file is below 2^32 bytes, and this one is no longer than it
    pixel_turned_store(to, 0ULL, (embed_u32)size);
    pixel_turned_store(to, 4ULL, kind);
    pixel_copy(to + CHUNK_HEAD, data, size);
    pixel_turned_store(to, CHUNK_HEAD + size, (embed_u32)zip_crc32(to + 4ULL, size + 4ULL));
    file->size += CHUNK_HEAD + size + CHUNK_SUM;
}

// The chunks before the pixels go into the file of the frame as they are. The first chunk gets the size of the frame,
// and those of the animation stay out
static void file_begun(ApngFile *file, const unsigned char *bytes, unsigned long long length, const ApngFrame *frame)
{
    pixel_copy(file->cell, bytes, SIGNATURE_BYTES);
    file->size = SIGNATURE_BYTES;
    file->data = 0ULL;
    ApngWalk walk = walk_begun(bytes, length);
    while (chunk_next(&walk) && (walk.kind != CHUNK_IDAT) && (walk.kind != CHUNK_IEND))
    {
        if (walk.kind == CHUNK_IHDR)
        {
            unsigned char head[IHDR_BYTES];
            pixel_copy(head, bytes + walk.data, IHDR_BYTES);
            pixel_turned_store(head, 0ULL, frame->width);
            pixel_turned_store(head, 4ULL, frame->height);
            chunk_put(file, CHUNK_IHDR, head, IHDR_BYTES);
        }
        else if ((walk.kind != CHUNK_ACTL) && (walk.kind != CHUNK_FCTL) && (walk.kind != CHUNK_FDAT))
        {
            chunk_put(file, walk.kind, bytes + walk.data, walk.size);
        }
    }
}

// the file of the frame ended and read into a new image
static PixelImage *file_read(ApngFile *file, const ApngFrame *frame)
{
    chunk_put(file, CHUNK_IEND, file->cell, 0ULL);
    PixelImage *const image = pixel_image_work(frame->width, frame->height, 0u);
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    Raster raster = {.width = image->width, .height = image->height, .pixels = image->pixels};
    if (EMBED_CALL(formats_png.read, PngCfg, .bytes = file->cell, .size = file->size, .raster = &raster,
                   .capacity = (unsigned long long)image->width * image->height, .width_max = image->width,
                   .height_max = image->height, .owner = PIXEL_OWNER) != PNG_READ)
    {
        pixel_image_free(image);
        return EMBED_NULL;
    }
    return image;
}

// the image of the frame put on the picture `shown`. A clear pixel has no color in a sprite
static void frame_put(const ApngFrame *frame, const PixelImage *image, PixelImage *shown)
{
    for (unsigned int y = 0u; y < frame->height; y += 1u)
    {
        Color *const to = shown->pixels + (((embed_word)(frame->top + y) * shown->width) + frame->left);
        const Color *const from = image->pixels + ((embed_word)y * image->width);
        for (unsigned int x = 0u; x < frame->width; x += 1u)
        {
            const Color color = (ALPHA_OF(from[x]) != 0u) ? from[x] : 0u;
            to[x] = (frame->blend == BLEND_OVER) ? pixel_over(to[x], color, 0u, 255u) : color;
        }
    }
}

static void frame_cleared(const ApngFrame *frame, PixelImage *shown)
{
    for (unsigned int y = 0u; y < frame->height; y += 1u)
    {
        Color *const to = shown->pixels + (((embed_word)(frame->top + y) * shown->width) + frame->left);
        for (unsigned int x = 0u; x < frame->width; x += 1u)
        {
            to[x] = 0u;
        }
    }
}

// the picture `shown` after the frame `at` goes into the sprite, and then what the frame leaves for the next one
static int frame_ended(PixelSprite *sprite, unsigned int at, ApngFile *file, const ApngFrame *frame, PixelImage *shown,
                       PixelImage *before)
{
    const unsigned long long picture = (unsigned long long)shown->width * shown->height * EMBED_SIZEOF(Color);
    PixelImage *const image = (file->data != 0ULL) ? file_read(file, frame) : EMBED_NULL;
    if (image == EMBED_NULL)
    {
        return 0;
    }
    pixel_copy(before->pixels, shown->pixels, picture);
    frame_put(frame, image, shown);
    pixel_image_free(image);
    sprite->duration[at] = frame->duration;
    const int whole = pixel_frame_kept(sprite, at, shown);
    // the first frame has no picture before it to go back to
    if ((frame->dispose == DISPOSE_CLEAR) || ((frame->dispose == DISPOSE_BACK) && (at == 0u)))
    {
        frame_cleared(frame, shown);
    }
    else if (frame->dispose == DISPOSE_BACK)
    {
        pixel_copy(shown->pixels, before->pixels, picture);
    }
    return whole;
}

static int frame_fits(const ApngFrame *frame, const PixelImage *shown)
{
    return (frame->width != 0u) && (frame->height != 0u) && (frame->width <= shown->width) &&
           (frame->height <= shown->height) && (frame->left <= (shown->width - frame->width)) &&
           (frame->top <= (shown->height - frame->height));
}

// each frame of the file into `sprite`
static int frames_read(PixelSprite *sprite, const unsigned char *bytes, unsigned long long length, unsigned int frames,
                       ApngFile *file, PixelImage *shown, PixelImage *before)
{
    ApngWalk walk = walk_begun(bytes, length);
    ApngFrame frame = {0};
    unsigned int begun = 0u;
    int whole = 1;
    while (whole && chunk_next(&walk) && (walk.kind != CHUNK_IEND))
    {
        if ((walk.kind == CHUNK_FCTL) && (walk.size == FCTL_BYTES))
        {
            whole = (begun == 0u) || frame_ended(sprite, begun - 1u, file, &frame, shown, before);
            frame = frame_read(bytes, walk.data);
            whole = whole && frame_fits(&frame, shown);
            if (whole)
            {
                file_begun(file, bytes, length, &frame);
            }
            begun += 1u;
        }
        // the pixels before the first fcTL chunk are a picture that the animation does not show
        else if ((begun != 0u) && (walk.kind == CHUNK_IDAT))
        {
            chunk_put(file, CHUNK_IDAT, bytes + walk.data, walk.size);
            file->data += walk.size;
        }
        else if ((begun != 0u) && (walk.kind == CHUNK_FDAT) && (walk.size >= FDAT_NUMBER))
        {
            chunk_put(file, CHUNK_IDAT, bytes + walk.data + FDAT_NUMBER, walk.size - FDAT_NUMBER);
            file->data += walk.size - FDAT_NUMBER;
        }
    }
    return whole && (begun == frames) && frame_ended(sprite, begun - 1u, file, &frame, shown, before);
}

PixelSprite *pixel_apng_read(const unsigned char *bytes, unsigned long long length)
{
    ApngWalk walk = walk_begun(bytes, length);
    if (!chunk_next(&walk) || (walk.kind != CHUNK_IHDR) || (walk.size != IHDR_BYTES))
    {
        return EMBED_NULL;
    }
    const unsigned int frames = frames_counted(bytes, length);
    if (frames == 0u)
    {
        return EMBED_NULL;
    }
    const unsigned int width = pixel_turned_at(bytes, walk.data);
    const unsigned int height = pixel_turned_at(bytes, walk.data + 4ULL);
    PixelSprite *const sprite = pixel_sprite_plain(width, height, PIXEL_RGB, frames);
    PixelImage *const shown = (sprite != EMBED_NULL) ? pixel_image_work(width, height, 0u) : EMBED_NULL;
    PixelImage *const before = (shown != EMBED_NULL) ? pixel_image_work(width, height, 0u) : EMBED_NULL;
    ApngFile file = {.cell = (unsigned char *)pixel_work(length + FRAME_MORE)};
    const int whole = (before != EMBED_NULL) && (file.cell != EMBED_NULL) &&
                      frames_read(sprite, bytes, length, frames, &file, shown, before);
    pixel_cell_free(file.cell);
    pixel_image_free(before);
    pixel_image_free(shown);
    if (!whole)
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    return sprite;
}

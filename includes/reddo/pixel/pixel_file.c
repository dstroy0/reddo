// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_file.c: sprites from files and into files, by the end of the name. The files of Aseprite and the sprite text of
// reddo hold a whole sprite. The other formats hold its flat frames
#include "pixel.h"

#include "../reddo2d/image_file.h"
#include "../reddo2d/sprite_text.h"
#include "formats/gif/gif.h"
#include "formats/ico/ico_write.h"
#include "formats/jpeg/jpeg_write.h"
#include "formats/png/apng.h"
#include "formats/png/png_write.h"
#include "formats/webp/webp.h"

#define FILE_PATH 1024u

int pixel_type_reads(unsigned int type)
{
    // the types from the file of Aseprite to the ICO read
    return (type >= PIXEL_TYPE_ASEPRITE) && (type <= PIXEL_TYPE_ICO);
}

unsigned char *pixel_file_bytes(const char *path, unsigned long long *length)
{
    unsigned long long size = 0ULL;
    if (!platform_file_size(path, &size) || (size == 0ULL) || (size > PIXEL_FILE_MOST))
    {
        return EMBED_NULL;
    }
    unsigned char *const bytes = (unsigned char *)pixel_work(size + 1ULL);
    if ((bytes != EMBED_NULL) && !platform_file_read(path, bytes, size, length))
    {
        pixel_cell_free(bytes);
        return EMBED_NULL;
    }
    return bytes;
}

// ---- the read ----

// a PNG, a JPEG or a WebP as a sprite of one frame
static PixelSprite *picture_read(const char *path)
{
    unsigned int width = 0u;
    unsigned int height = 0u;
    if (EMBED_CALL(reddo2d_image_file.sized, Reddo2dImageFileCfg, .path = path, .width_out = &width,
                   .height_out = &height, .owner = PIXEL_OWNER) != REDDO2D_READ)
    {
        return EMBED_NULL;
    }
    PixelSprite *const sprite = pixel_sprite_made(width, height, PIXEL_RGB);
    PixelPlain *const plain = (sprite != EMBED_NULL) ? pixel_plain_work(width, height) : EMBED_NULL;
    int whole = (plain != EMBED_NULL) && pixel_frames_opened(sprite, 0u, 1u) && pixel_layers_opened(sprite, 0u, 1u);
    if (whole)
    {
        Raster raster = {.width = width, .height = height, .pixels = plain->pixels};
        whole = EMBED_CALL(reddo2d_image_file.read, Reddo2dImageFileCfg, .path = path, .raster = &raster,
                           .owner = PIXEL_OWNER) == REDDO2D_READ;
    }
    const embed_word count = whole ? ((embed_word)width * height) : 0u;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        plain->pixels[at] = (ALPHA_OF(plain->pixels[at]) != 0u) ? plain->pixels[at] : 0u;
    }
    PixelImage *const image = whole ? pixel_plain_filed(plain, 0u) : EMBED_NULL;
    pixel_cell_free(plain);
    if (image == EMBED_NULL)
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    return sprite;
}

// the sprite text of reddo, by way of the bytes of its file of Aseprite
static PixelSprite *text_read(const unsigned char *bytes, unsigned long long length)
{
    Reddo2dShadow file;
    pixel_out_begun(&file);
    unsigned int line = 0u;
    // a file of the studio is below 2^31 bytes
    const unsigned int answer =
        EMBED_CALL(reddo2d_sprite_text.exported, Reddo2dSpriteTextCfg, .text = (const char *)bytes,
                   .length = (unsigned int)length, .text_out = &file, .owner = PIXEL_OWNER, .line_out = &line);
    const unsigned long long size = reddo2d_shadow_size(&file);
    unsigned char *const made = (answer == REDDO2D_READ) ? (unsigned char *)pixel_work(size) : EMBED_NULL;
    PixelSprite *sprite = EMBED_NULL;
    if ((made != EMBED_NULL) && reddo2d_shadow_read(&file, 0ULL, made, size))
    {
        sprite = pixel_ase_read(made, size);
    }
    pixel_cell_free(made);
    reddo2d_shadow_ended(&file);
    return sprite;
}

static PixelSprite *bytes_read(unsigned int type, const unsigned char *bytes, unsigned long long length)
{
    switch (type)
    {
    case PIXEL_TYPE_ASEPRITE:
        return pixel_ase_read(bytes, length);
    case PIXEL_TYPE_SPRITE:
        return text_read(bytes, length);
    case PIXEL_TYPE_GIF:
        return pixel_gif_read(bytes, length);
    case PIXEL_TYPE_FLI:
        return pixel_fli_read(bytes, length);
    case PIXEL_TYPE_APNG:
        return pixel_apng_read(bytes, length);
    default:
        return pixel_simple_read(type, bytes, length);
    }
}

PixelSprite *pixel_file_read(const char *path)
{
    const unsigned int type = pixel_path_type(path);
    PixelSprite *sprite = EMBED_NULL;
    if ((type == PIXEL_TYPE_PNG) || (type == PIXEL_TYPE_JPEG) || (type == PIXEL_TYPE_WEBP))
    {
        sprite = picture_read(path);
    }
    else if (pixel_type_reads(type))
    {
        unsigned long long length = 0ULL;
        unsigned char *const bytes = pixel_file_bytes(path, &length);
        sprite = (bytes != EMBED_NULL) ? bytes_read(type, bytes, length) : EMBED_NULL;
        pixel_cell_free(bytes);
    }
    if ((sprite != EMBED_NULL) && (sprite->colors == 0u))
    {
        pixel_preset(sprite, PIXEL_PRESET_DB32);
    }
    return sprite;
}

// ---- the write ----

PixelPlain *pixel_plain_sized(const PixelPlain *image, unsigned int scale)
{
    PixelPlain *const made = pixel_plain_work(image->width * scale, image->height * scale);
    for (unsigned int y = 0u; (made != EMBED_NULL) && (y < made->height); y += 1u)
    {
        for (unsigned int x = 0u; x < made->width; x += 1u)
        {
            made->pixels[((embed_word)y * made->width) + x] =
                image->pixels[((embed_word)(y / scale) * image->width) + (x / scale)];
        }
    }
    return made;
}

PixelPlain *pixel_frame_plain(const PixelSprite *sprite, unsigned int layer, unsigned int frame, unsigned int scale)
{
    PixelImage *const flat = pixel_flat_layer(sprite, frame, layer);
    PixelPlain *const plain = (flat != EMBED_NULL) ? pixel_plain_of(flat) : EMBED_NULL;
    pixel_image_free(flat);
    if ((plain == EMBED_NULL) || (scale <= 1u))
    {
        return plain;
    }
    PixelPlain *const made = pixel_plain_sized(plain, scale);
    pixel_cell_free(plain);
    return made;
}

// the frame `frame` as the export asks for it: of one layer or of each, at its scale
static PixelPlain *frame_made(const PixelSprite *sprite, const PixelExport *how, unsigned int frame)
{
    return pixel_frame_plain(sprite, how->layer, frame, how->scale);
}

// the colors of the image with their alpha in them, as the writers of GIF and JPEG take them
static void image_multiplied(PixelPlain *image)
{
    const embed_word count = (embed_word)image->width * image->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const Color color = image->pixels[at];
        const unsigned int alpha = ALPHA_OF(color);
        image->pixels[at] = RGBA(((RED_OF(color) * alpha) + 127u) / 255u, ((GREEN_OF(color) * alpha) + 127u) / 255u,
                                 ((BLUE_OF(color) * alpha) + 127u) / 255u, alpha);
    }
}

// The answer of a codec that wrote `size` bytes at `made`, or 0 where it did not. The cell goes back
static int made_put(Reddo2dShadow *out, unsigned char *made, int whole, unsigned long long size)
{
    // Explicit cast reads the bytes as the characters that a line takes
    const int put = whole && (mmgr_line_put_n(&out->line, (const char *)made, size) == size);
    pixel_cell_free(made);
    return put;
}

static int png_put(Reddo2dShadow *out, const Raster *raster)
{
    const unsigned long long room =
        EMBED_CALL(formats_png_write.bound, PngWriteCfg, .width = raster->width, .height = raster->height);
    unsigned char *const to = (room != 0ULL) ? (unsigned char *)pixel_work(room) : EMBED_NULL;
    unsigned long long size = 0ULL;
    const int whole = (to != EMBED_NULL) && (EMBED_CALL(formats_png_write.written, PngWriteCfg, .width = raster->width,
                                                        .height = raster->height, .raster = raster, .out = to,
                                                        .room = room, .size_out = &size) == PNG_WRITTEN);
    return made_put(out, to, whole, size);
}

int pixel_png_written(const char *path, const Raster *raster)
{
    Reddo2dShadow out;
    pixel_out_begun(&out);
    const int put = png_put(&out, raster);
    return pixel_out_filed(&out, path) && put;
}

static int gif_put(Reddo2dShadow *out, const PixelSprite *sprite, const PixelExport *how)
{
    const unsigned int width = sprite->width * how->scale;
    const unsigned int height = sprite->height * how->scale;
    const unsigned long long frame_room = EMBED_CALL(formats_gif.frame_bound, GifCfg, .width = width, .height = height);
    const unsigned long long room = (frame_room > GIF_HEAD_BYTES) ? frame_room : GIF_HEAD_BYTES;
    unsigned char *const to = (unsigned char *)pixel_work(room);
    unsigned long long size = 0ULL;
    int whole = (to != EMBED_NULL) &&
                (EMBED_CALL(formats_gif.head, GifCfg, .width = width, .height = height, .forever = (int)how->forever,
                            .out = to, .room = room, .size_out = &size) == GIF_WRITTEN);
    whole = whole && (mmgr_line_put_n(&out->line, (const char *)to, size) == size);
    unsigned long long time = 0ULL;
    for (unsigned int frame = how->from; whole && (frame <= how->to); frame += 1u)
    {
        PixelPlain *const image = frame_made(sprite, how, frame);
        whole = image != EMBED_NULL;
        if (whole)
        {
            image_multiplied(image);
            const Raster raster = {.width = width, .height = height, .pixels = image->pixels};
            // The times of a GIF are hundredths. The rest of each goes on to the next, and the whole stays the same
            const unsigned long long before = (time + 5ULL) / 10ULL;
            time += pixel_duration(sprite, frame);
            const unsigned long long delay = ((time + 5ULL) / 10ULL) - before;
            whole = EMBED_CALL(formats_gif.frame, GifCfg, .width = width, .height = height, .raster = &raster,
                               .colors = GIF_COLORS_MAX, .alpha_threshold = 128u, .quality = GIF_QUALITY_MOST,
                               .delay = (delay < GIF_DELAY_MAX) ? (unsigned int)delay : GIF_DELAY_MAX, .out = to,
                               .room = room, .size_out = &size, .owner = PIXEL_OWNER) == GIF_WRITTEN;
            whole = whole && (mmgr_line_put_n(&out->line, (const char *)to, size) == size);
        }
        pixel_cell_free(image);
    }
    whole = whole && (EMBED_CALL(formats_gif.end, GifCfg, .out = to, .room = room, .size_out = &size) == GIF_WRITTEN);
    return made_put(out, to, whole, size);
}

static int webp_put(Reddo2dShadow *out, const PixelSprite *sprite, const PixelExport *how)
{
    const unsigned int width = sprite->width * how->scale;
    const unsigned int height = sprite->height * how->scale;
    const int moves = how->to > how->from;
    const unsigned long long room = EMBED_CALL(formats_webp.bound, WebpCfg, .width = width, .height = height);
    unsigned char *const to = (room != 0ULL) ? (unsigned char *)pixel_work(room) : EMBED_NULL;
    int whole = to != EMBED_NULL;
    // the head counts the bytes of the frames, and thus it goes over its place last
    pixel_zeros_put(out, moves ? WEBP_HEAD_BYTES : 0u);
    unsigned long long size = 0ULL;
    for (unsigned int frame = how->from; whole && (frame <= how->to); frame += 1u)
    {
        PixelPlain *const image = frame_made(sprite, how, frame);
        whole = image != EMBED_NULL;
        if (whole)
        {
            const Raster raster = {.width = width, .height = height, .pixels = image->pixels};
            const WebpCfg args = {.width = width,
                                  .height = height,
                                  .raster = &raster,
                                  .effort = 4u,
                                  .lossy = (how->quality != 0u) && (how->quality < 100u),
                                  .quality = how->quality,
                                  .delay = pixel_duration(sprite, frame),
                                  .out = to,
                                  .room = room,
                                  .size_out = &size,
                                  .owner = PIXEL_OWNER};
            whole = (moves ? formats_webp.frame(&args) : formats_webp.written(&args)) == WEBP_WRITTEN;
            whole = whole && (mmgr_line_put_n(&out->line, (const char *)to, size) == size);
        }
        pixel_cell_free(image);
    }
    pixel_cell_free(to);
    if (whole && moves)
    {
        unsigned char head[WEBP_HEAD_BYTES];
        whole = (EMBED_CALL(formats_webp.head, WebpCfg, .width = width, .height = height,
                            .bytes = reddo2d_shadow_size(out) - WEBP_HEAD_BYTES, .forever = (int)how->forever,
                            .alpha = 1, .out = head, .room = WEBP_HEAD_BYTES, .size_out = &size) == WEBP_WRITTEN) &&
                reddo2d_shadow_rewritten(out, 0ULL, head, WEBP_HEAD_BYTES);
    }
    return whole;
}

// One frame of an APNG onto `out`, with the head of the file before the first. The PNG of the frame goes into `cell`
// after the room that its chunks need
static int apng_frame_put(Reddo2dShadow *out, const PixelSprite *sprite, const PixelExport *how, unsigned int frame,
                          unsigned char *cell, unsigned long long room)
{
    PixelPlain *const image = frame_made(sprite, how, frame);
    if (image == EMBED_NULL)
    {
        return 0;
    }
    const Raster raster = {.width = image->width, .height = image->height, .pixels = image->pixels};
    unsigned char *const png = cell + APNG_FRAME_BEFORE;
    unsigned long long bytes = 0ULL;
    int whole =
        EMBED_CALL(formats_png_write.written, PngWriteCfg, .width = raster.width, .height = raster.height,
                   .raster = &raster, .out = png, .room = room - APNG_FRAME_BEFORE, .size_out = &bytes) == PNG_WRITTEN;
    pixel_cell_free(image);
    unsigned long long size = 0ULL;
    if (whole && (frame == how->from))
    {
        unsigned char head[APNG_HEAD_BYTES];
        whole = (EMBED_CALL(formats_apng.head, ApngCfg, .frames = how->to - how->from + 1u,
                            .forever = (int)how->forever, .png = png, .png_bytes = bytes, .out = head,
                            .room = APNG_HEAD_BYTES, .size_out = &size) == APNG_WRITTEN) &&
                (mmgr_line_put_n(&out->line, (const char *)head, size) == size);
    }
    const unsigned int delay = pixel_duration(sprite, frame);
    unsigned long long from = 0ULL;
    return whole &&
           (EMBED_CALL(formats_apng.frame, ApngCfg, .png_bytes = bytes, .frame = frame - how->from,
                       .delay = (delay < APNG_DELAY_MAX) ? delay : APNG_DELAY_MAX, .out = cell, .room = room,
                       .from_out = &from, .size_out = &size) == APNG_WRITTEN) &&
           (mmgr_line_put_n(&out->line, (const char *)cell + from, size) == size);
}

static int apng_put(Reddo2dShadow *out, const PixelSprite *sprite, const PixelExport *how)
{
    // the chunks of a frame are at most the PNG, the bytes before it and one more head of a chunk
    const unsigned long long room =
        EMBED_CALL(formats_png_write.bound, PngWriteCfg, .width = sprite->width * how->scale,
                   .height = sprite->height * how->scale) +
        APNG_FRAME_BEFORE + 64ULL;
    unsigned char *const cell = (unsigned char *)pixel_work(room);
    int whole = cell != EMBED_NULL;
    for (unsigned int frame = how->from; whole && (frame <= how->to); frame += 1u)
    {
        whole = apng_frame_put(out, sprite, how, frame, cell, room);
    }
    unsigned long long size = 0ULL;
    whole =
        whole && (EMBED_CALL(formats_apng.end, ApngCfg, .out = cell, .room = room, .size_out = &size) == APNG_WRITTEN);
    return made_put(out, cell, whole, size);
}

// the picture that the writer of an icon asks for. The studio writes one file at a time, on one thread
static const PixelPlain *s_icon;

// the picture in the middle of the square of an icon
static int icon_drawn(unsigned int size, Color *pixels)
{
    const int left = ((int)size - (int)s_icon->width) / 2;
    const int top = ((int)size - (int)s_icon->height) / 2;
    for (unsigned int at = 0u; at < (size * size); at += 1u)
    {
        const int x = (int)(at % size) - left;
        const int y = (int)(at / size) - top;
        const int inside = (x >= 0) && (y >= 0) && (x < (int)s_icon->width) && (y < (int)s_icon->height);
        pixels[at] = inside ? s_icon->pixels[((embed_word)y * s_icon->width) + (embed_word)x] : 0u;
    }
    return 1;
}

static int icon_put(Reddo2dShadow *out, const PixelPlain *image)
{
    const unsigned int size = (image->width > image->height) ? image->width : image->height;
    const unsigned long long room = EMBED_CALL(formats_ico_write.bound, IcoWriteCfg, .sizes = &size, .count = 1u);
    PixelPlain *const pixels = (room != 0ULL) ? pixel_plain_work(size, size) : EMBED_NULL;
    unsigned char *const to = (pixels != EMBED_NULL) ? (unsigned char *)pixel_work(room) : EMBED_NULL;
    unsigned long long length = 0ULL;
    s_icon = image;
    const int whole = (to != EMBED_NULL) && (EMBED_CALL(formats_ico_write.written, IcoWriteCfg, .sizes = &size,
                                                        .count = 1u, .drawn = icon_drawn, .pixels = pixels->pixels,
                                                        .out = to, .room = room, .size_out = &length) == ICO_WRITTEN);
    pixel_cell_free(pixels);
    return made_put(out, to, whole, length);
}

static int jpeg_put(Reddo2dShadow *out, PixelPlain *image, unsigned int quality)
{
    const unsigned int best = ((quality != 0u) && (quality <= 100u)) ? quality : 95u;
    image_multiplied(image);
    const Raster raster = {.width = image->width, .height = image->height, .pixels = image->pixels};
    const unsigned long long room = EMBED_CALL(formats_jpeg_write.bound, JpegWriteCfg, .width = image->width,
                                               .height = image->height, .quality = best);
    unsigned char *const to = (room != 0ULL) ? (unsigned char *)pixel_work(room) : EMBED_NULL;
    unsigned long long size = 0ULL;
    const int whole = (to != EMBED_NULL) &&
                      (EMBED_CALL(formats_jpeg_write.written, JpegWriteCfg, .width = image->width,
                                  .height = image->height, .raster = &raster, .quality = best, .ground = 0xffffffffu,
                                  .out = to, .room = room, .size_out = &size) == JPEG_WRITTEN);
    return made_put(out, to, whole, size);
}

// The picture as SVG or CSS, with the name of the file `path` as its title. The runs of one color of a picture at its
// own size are whole at each scale, and thus the scale goes into their numbers
static int part_file_put(Reddo2dShadow *out, unsigned int type, const PixelPlain *image, unsigned int scale,
                         const char *path)
{
    char title[FILE_PATH];
    const char *const name = pixel_path_name(path);
    // the name begins inside the path
    const unsigned long long length = pixel_path_stem(path) - (unsigned long long)(name - path);
    VerbaLinea line = mmgr_line_over(title, FILE_PATH);
    (void)mmgr_line_put_n(&line, name, length);
    (void)mmgr_line_finish(&line);
    return pixel_part_written(type, image, title, scale, out);
}

// One frame put in the format `type` for the file `path`: 1, or 0 where it does not go or the type has no writer
static int still_put(Reddo2dShadow *out, unsigned int type, PixelPlain *image, const PixelExport *how, const char *path)
{
    if ((type == PIXEL_TYPE_SVG) || (type == PIXEL_TYPE_CSS))
    {
        return part_file_put(out, type, image, how->scale, path);
    }
    const Raster raster = {.width = image->width, .height = image->height, .pixels = image->pixels};
    switch (type)
    {
    case PIXEL_TYPE_PNG:
        return png_put(out, &raster);
    case PIXEL_TYPE_JPEG:
        return jpeg_put(out, image, how->quality);
    case PIXEL_TYPE_ICO:
        return icon_put(out, image);
    default:
        return pixel_simple_written(type, image, out);
    }
}

// `path` with the number of the frame `number` before its end. 1, or 0 where it does not fit
static int path_numbered(char *to, const char *path, unsigned int number)
{
    const unsigned long long stem = pixel_path_stem(path);
    VerbaLinea line = mmgr_line_over(to, FILE_PATH);
    (void)mmgr_line_put_n(&line, path, stem);
    mmgr_line_decimal(&line, number, 1u);
    mmgr_line_put(&line, path + stem);
    return mmgr_line_finish(&line) != 0u;
}

// the sprite text, by way of the bytes of the file of Aseprite
static int text_written(const char *path, Reddo2dShadow *file)
{
    Reddo2dShadow text;
    Reddo2dShadow notes;
    pixel_out_begun(&text);
    pixel_out_begun(&notes);
    unsigned int line = 0u;
    const unsigned long long length = reddo2d_shadow_size(file);
    const char *const bytes = reddo2d_shadow_bytes(file);
    // a file of the studio is below 2^31 bytes
    const int whole =
        (bytes != EMBED_NULL) &&
        (EMBED_CALL(reddo2d_sprite_text.imported, Reddo2dSpriteTextCfg, .text = bytes, .length = (unsigned int)length,
                    .text_out = &text, .notes_out = &notes, .owner = PIXEL_OWNER, .line_out = &line) == REDDO2D_READ);
    reddo2d_shadow_ended(&notes);
    if (!whole)
    {
        reddo2d_shadow_ended(&text);
        return 0;
    }
    return pixel_out_filed(&text, path);
}

// each frame of the export as a file of its own, in a format of one picture
static int stills_written(const PixelSprite *sprite, unsigned int type, const char *path, const PixelExport *how)
{
    PixelExport drawn = *how;
    drawn.scale = ((type == PIXEL_TYPE_SVG) || (type == PIXEL_TYPE_CSS)) ? 1u : how->scale;
    int written = 1;
    for (unsigned int frame = how->from; written && (frame <= how->to); frame += 1u)
    {
        PixelPlain *const image = frame_made(sprite, &drawn, frame);
        char numbered[FILE_PATH];
        const char *place = path;
        if (how->to > how->from)
        {
            written = path_numbered(numbered, path, frame - how->from + 1u);
            place = numbered;
        }
        Reddo2dShadow out;
        pixel_out_begun(&out);
        written = written && (image != EMBED_NULL) && still_put(&out, type, image, how, place);
        if (written)
        {
            written = pixel_out_filed(&out, place);
        }
        else
        {
            reddo2d_shadow_ended(&out);
        }
        pixel_cell_free(image);
    }
    return written;
}

int pixel_file_written(const PixelSprite *sprite, const char *path, const PixelExport *how)
{
    const unsigned int type = pixel_path_type(path);
    PixelExport plain = *how;
    plain.scale = (how->scale != 0u) ? how->scale : 1u;
    plain.to = (how->to < sprite->frames) ? how->to : (sprite->frames - 1u);
    plain.from = (how->from <= plain.to) ? how->from : plain.to;
    Reddo2dShadow out;
    pixel_out_begun(&out);
    int put = 0;
    switch (type)
    {
    case PIXEL_TYPE_ASEPRITE:
    case PIXEL_TYPE_SPRITE:
        put = pixel_ase_written(sprite, &out);
        break;
    case PIXEL_TYPE_GIF:
        put = gif_put(&out, sprite, &plain);
        break;
    case PIXEL_TYPE_WEBP:
        put = webp_put(&out, sprite, &plain);
        break;
    case PIXEL_TYPE_APNG:
        put = apng_put(&out, sprite, &plain);
        break;
    case PIXEL_TYPE_FLI:
        put = pixel_fli_written(sprite, &plain, &out);
        break;
    default:
        reddo2d_shadow_ended(&out);
        return stills_written(sprite, type, path, &plain);
    }
    if (put && (type != PIXEL_TYPE_SPRITE))
    {
        return pixel_out_filed(&out, path);
    }
    const int written = put && text_written(path, &out);
    reddo2d_shadow_ended(&out);
    return written;
}

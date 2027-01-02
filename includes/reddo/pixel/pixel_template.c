// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_template.c: the templates of the studio. A template is a text with words in braces, and each word that the
// ruleset knows gives way to its value. The names of the frames of a sheet are templates. So are the lines of a picture
// as SVG or CSS, whose files are in the folder parts
#include "pixel.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the characters of a template in the table of paths of the ruleset
#define PATH_OPEN 2u
#define PATH_CLOSE 3u
#define PATH_DIGITS 4u
// the lines of a file of the folder parts: before the pixels, for each run of them, and after them
#define PART_HEAD 0u
#define PART_RUN 1u
#define PART_END 2u
#define PART_LINES 3u

static void value_put(VerbaLinea *out, const PixelFillValue *value, StatementWord digits)
{
    double first = 0.0;
    switch (value->kind)
    {
    case PIXEL_FILL_TEXT:
        mmgr_line_put(out, value->text);
        return;
    case PIXEL_FILL_NUMBER:
        // the digits after the word are the number of the first one, and their count is the least width
        (void)((digits.length != 0u) ? statement_number(digits, &first) : REDDO2D_READ);
        mmgr_line_decimal(out, value->number + (embed_u64)first, (digits.length != 0u) ? digits.length : 1u);
        return;
    case PIXEL_FILL_COLOR:
        mmgr_line_hex(out, value->number, 6u);
        return;
    case PIXEL_FILL_COLOR_ALPHA:
        mmgr_line_hex(out, value->number, 8u);
        return;
    case PIXEL_FILL_SHARE:
        mmgr_line_fixed(out, (double)value->number / 255.0, 3u, 0u, EMBED_FALSE);
        return;
    default:
        return;
    }
}

void pixel_filled(VerbaLinea *out, const char *text, unsigned long long length, const PixelFill *fill)
{
    const char *const open = pixel_word(PIXEL_WORDS_PATH, PATH_OPEN);
    const char *const close = pixel_word(PIXEL_WORDS_PATH, PATH_CLOSE);
    const char *const digits = pixel_word(PIXEL_WORDS_PATH, PATH_DIGITS);
    unsigned long long at = 0ULL;
    while ((digits != EMBED_NULL) && (at < length))
    {
        const unsigned long long plain =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at, .cap = length - at, .other = open);
        (void)mmgr_line_put_n(out, text + at, plain);
        at += plain;
        if (at == length)
        {
            return;
        }
        const char *const word = text + at + 1ULL;
        const unsigned long long left = length - at - 1ULL;
        const unsigned long long whole =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word, .cap = left, .other = close);
        const unsigned long long first =
            whole - EMBED_CALL(cellul.span_last, CatenaFinitaCfg, .src = word, .cap = whole, .other = digits);
        const unsigned int part = (whole < left) ? pixel_word_code(PIXEL_WORDS_PART, word, first) : PIXEL_NONE;
        if (part < PIXEL_PARTS)
        {
            // the digits of a word in braces are far below 2^32
            value_put(out, &fill->value[part], (StatementWord){word + first, (unsigned int)(whole - first)});
            at += whole + 2ULL;
        }
        else
        {
            // a brace with another word in it is a brace of the text
            mmgr_line_put(out, open);
            at += 1ULL;
        }
    }
}

// the line `line` of the file `file` of the folder parts, with its line end
static void part_put(VerbaLinea *out, const BundledFile *file, unsigned int line, const PixelFill *fill)
{
    // Explicit casts read the bytes as a text, and a part is a few hundred bytes
    const char *const text = (const char *)file->text;
    StatementLine read = statement_line(text, (unsigned int)file->size, 0u);
    for (unsigned int at = 0u; at < line; at += 1u)
    {
        read = statement_line(text, (unsigned int)file->size, read.next);
    }
    pixel_filled(out, text + read.at, read.next - read.at, fill);
}

int pixel_part_written(unsigned int type, const PixelPlain *image, const char *title, unsigned int scale,
                       Reddo2dShadow *out)
{
    // the files of the folder in the order of their names
    const unsigned int place = (type == PIXEL_TYPE_SVG) ? 1u : 0u;
    if (((type != PIXEL_TYPE_SVG) && (type != PIXEL_TYPE_CSS)) || (place >= bundled_pixel_parts_count()))
    {
        return 0;
    }
    const BundledFile *const file = &bundled_pixel_parts()[place];
    PixelFill fill = {.value = {[PIXEL_PART_TITLE] = {PIXEL_FILL_TEXT, 0u, title},
                                [PIXEL_PART_WIDTH] = {PIXEL_FILL_NUMBER, (embed_u64)image->width * scale, EMBED_NULL},
                                [PIXEL_PART_HEIGHT] = {PIXEL_FILL_NUMBER, (embed_u64)image->height * scale, EMBED_NULL},
                                [PIXEL_PART_SIZE] = {PIXEL_FILL_NUMBER, scale, EMBED_NULL}}};
    part_put(&out->line, file, PART_HEAD, &fill);
    for (unsigned int y = 0u; y < image->height; y += 1u)
    {
        const embed_u32 *const row = image->pixels + ((embed_word)y * image->width);
        unsigned int run = 1u;
        for (unsigned int x = 0u; x < image->width; x += run)
        {
            const Color color = row[x];
            run = 1u;
            // a shadow of CSS has the sides of its element, and thus each pixel has one of its own
            while ((type == PIXEL_TYPE_SVG) && ((x + run) < image->width) && (row[x + run] == color))
            {
                run += 1u;
            }
            if (ALPHA_OF(color) == 0u)
            {
                continue;
            }
            fill.value[PIXEL_PART_X] = (PixelFillValue){PIXEL_FILL_NUMBER, (embed_u64)x * scale, EMBED_NULL};
            fill.value[PIXEL_PART_Y] = (PixelFillValue){PIXEL_FILL_NUMBER, (embed_u64)y * scale, EMBED_NULL};
            fill.value[PIXEL_PART_RUN] = (PixelFillValue){PIXEL_FILL_NUMBER, (embed_u64)run * scale, EMBED_NULL};
            fill.value[PIXEL_PART_COLOR] = (PixelFillValue){PIXEL_FILL_COLOR, color & 0x00ffffffu, EMBED_NULL};
            // the alpha goes last in the text, and it is the high byte of the color. The cast keeps the 32 bits of both
            fill.value[PIXEL_PART_HEX] =
                (PixelFillValue){PIXEL_FILL_COLOR_ALPHA, (embed_u32)((color << 8u) | ALPHA_OF(color)), EMBED_NULL};
            fill.value[PIXEL_PART_ALPHA] = (PixelFillValue){PIXEL_FILL_SHARE, ALPHA_OF(color), EMBED_NULL};
            part_put(&out->line, file, PART_RUN, &fill);
        }
    }
    part_put(&out->line, file, PART_END, &fill);
    return mmgr_line_ok(&out->line) != EMBED_FALSE;
}

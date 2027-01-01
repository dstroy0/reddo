// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_bitmap.c: the bitmap font that a game draws with (font_bitmap.h). The statements have the same words in each
// form of a font text. Thus the read takes `info`, `common`, `page`, `char` and `kerning` where they stand, and it
// passes over the bodies of an XML file.
//
// The first pass counts the characters and the kernings. The second one fills the tables, and one sort then puts each
// table in order. A find is a binary search
#include "font_bitmap.h"
#include "base/arith/arith.h"
#include "font_text_internal.h"
#include "graphics/raster/raster_resampled.h"

// the greatest side of a page and the greatest number of an offset, which a float holds whole
#define BITMAP_SIDE 65535.0
// the pixels of all images of the characters at most
#define BITMAP_PIXELS (1ULL << 26u)
// the value of a channel in `common` that is a constant and no shape
#define BITMAP_CONSTANT 3.0

// a read of a font text: the font, the words of the statement and their count
typedef struct
{
    Reddo2dFontBitmap *font;
    StatementWord words[REDDO2D_WORDS];
    unsigned int count;
} BitmapRead;

// The number of the key `key` of the statement into `value`, which stays for no such key. The answer is REDDO2D_READ,
// REDDO2D_NUMBER, or REDDO2D_RANGE outside of `least` to `most`
static unsigned int bitmap_number(const BitmapRead *read, const char *key, double least, double most, double *value)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < read->count); at += 2u)
    {
        // a value with nothing in it is a value that the file does not give
        if (statement_word_is(read->words[at], key) && (read->words[at + 1u].length != 0u))
        {
            double number = 0.0;
            answer = statement_number(read->words[at + 1u], &number);
            answer = ((answer == REDDO2D_READ) && !((number >= least) && (number <= most))) ? REDDO2D_RANGE : answer;
            *value = (answer == REDDO2D_READ) ? number : *value;
        }
    }
    return answer;
}

// the whole number of the key `key` from 0 to `most` into `value`: the answer
static unsigned int bitmap_whole(const BitmapRead *read, const char *key, double most, unsigned int *value)
{
    double number = (double)*value;
    const unsigned int answer = bitmap_number(read, key, 0.0, most, &number);
    // the range holds the number inside an unsigned int
    *value = (unsigned int)number;
    return ((answer == REDDO2D_READ) && ((double)*value != number)) ? REDDO2D_RANGE : answer;
}

// the number of the key `key` as a float into `value`: the answer
static unsigned int bitmap_real(const BitmapRead *read, const char *key, float *value)
{
    double number = (double)*value;
    const unsigned int answer = bitmap_number(read, key, -BITMAP_SIDE, BITMAP_SIDE, &number);
    // the range holds the number inside a float
    *value = (float)number;
    return answer;
}

// the statement `page`: the path of its image at the place of its `id`. The answer is REDDO2D_READ, or a refusal
static unsigned int bitmap_page_read(const BitmapRead *read)
{
    Reddo2dFontBitmap *const font = read->font;
    unsigned int id = 0u;
    unsigned int answer = bitmap_whole(read, "id", BITMAP_SIDE, &id);
    answer = ((answer == REDDO2D_READ) && (id >= REDDO2D_FONT_PAGES)) ? REDDO2D_TABLE_FULL : answer;
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < read->count); at += 2u)
    {
        if (statement_word_is(read->words[at], "file"))
        {
            VerbaLinea line = mmgr_line_over(font->paths[id], REDDO2D_FONT_PATH);
            font_plain_put(&line, read->words[at + 1u]);
            answer = (mmgr_line_finish(&line) != 0u) ? REDDO2D_READ : REDDO2D_TEXT_LONG;
        }
    }
    font->pages_count = ((answer == REDDO2D_READ) && (id >= font->pages_count)) ? (id + 1u) : font->pages_count;
    return answer;
}

// the statement `common`: the answer
static unsigned int bitmap_common_read(const BitmapRead *read)
{
    Reddo2dFontBitmap *const font = read->font;
    double packed = 0.0;
    double alpha = 0.0;
    double red = 0.0;
    int named = 0;
    unsigned int answer = bitmap_real(read, "lineHeight", &font->line_height);
    answer = (answer == REDDO2D_READ) ? bitmap_real(read, "base", &font->base) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_number(read, "packed", 0.0, 1.0, &packed) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_number(read, "alphaChnl", 0.0, 4.0, &alpha) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_number(read, "redChnl", 0.0, 4.0, &red) : answer;
    for (unsigned int at = 1u; (at + 1u) < read->count; at += 2u)
    {
        named = named || statement_word_is(read->words[at], "redChnl");
    }
    const int grey = named && (alpha >= BITMAP_CONSTANT) && (red < BITMAP_CONSTANT);
    font->form = (packed != 0.0) ? REDDO2D_FONT_PACKED : (grey ? REDDO2D_FONT_GREY : REDDO2D_FONT_COLORED);
    return answer;
}

// the statement `char` as the next character: the answer
static unsigned int bitmap_char_read(const BitmapRead *read)
{
    Reddo2dFontBitmap *const font = read->font;
    Reddo2dFontGlyph *const glyph = &font->glyphs[font->glyphs_count];
    double id = -1.0;
    unsigned int answer = bitmap_number(read, "id", -1.0, 4294967295.0, &id);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = glyph, .val = 0, .bytes = EMBED_SIZEOF(*glyph));
    glyph->channel = 15u;
    answer = (answer == REDDO2D_READ) ? bitmap_whole(read, "x", BITMAP_SIDE, &glyph->x) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_whole(read, "y", BITMAP_SIDE, &glyph->y) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_whole(read, "width", BITMAP_SIDE, &glyph->width) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_whole(read, "height", BITMAP_SIDE, &glyph->height) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_whole(read, "page", BITMAP_SIDE, &glyph->page) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_whole(read, "chnl", 15.0, &glyph->channel) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_real(read, "xoffset", &glyph->xoffset) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_real(read, "yoffset", &glyph->yoffset) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_real(read, "xadvance", &glyph->xadvance) : answer;
    // the character -1 is the image of a character that the font does not have, and no text asks for its number
    const int held = (answer == REDDO2D_READ) && (id >= 0.0);
    glyph->id = held ? (embed_u32)id : 0u;
    font->glyphs_count += held ? 1u : 0u;
    return answer;
}

// the statement `kerning` as the next kerning: the answer
static unsigned int bitmap_kerning_read(const BitmapRead *read)
{
    Reddo2dFontBitmap *const font = read->font;
    Reddo2dFontKerning *const kerning = &font->kernings[font->kernings_count];
    double first = -1.0;
    double second = -1.0;
    kerning->amount = 0.0f;
    unsigned int answer = bitmap_number(read, "first", -1.0, 4294967295.0, &first);
    answer = (answer == REDDO2D_READ) ? bitmap_number(read, "second", -1.0, 4294967295.0, &second) : answer;
    answer = (answer == REDDO2D_READ) ? bitmap_real(read, "amount", &kerning->amount) : answer;
    const int held = (answer == REDDO2D_READ) && (first >= 0.0) && (second >= 0.0);
    kerning->pair = held ? (((embed_u64)first << 32u) | (embed_u64)second) : 0ULL;
    font->kernings_count += held ? 1u : 0u;
    return answer;
}

static int bitmap_glyph_order(const void *left, const void *right)
{
    // each record is one of the table of the characters
    const embed_u32 one = ((const Reddo2dFontGlyph *)left)->id;
    const embed_u32 other = ((const Reddo2dFontGlyph *)right)->id;
    return (one > other) - (one < other);
}

static int bitmap_kerning_order(const void *left, const void *right)
{
    // each record is one of the table of the kernings
    const embed_u64 one = ((const Reddo2dFontKerning *)left)->pair;
    const embed_u64 other = ((const Reddo2dFontKerning *)right)->pair;
    return (one > other) - (one < other);
}

// Each statement of the text of `args` into the font, or its characters and its kernings counted where `counted` is 1.
// The answer is REDDO2D_READ, or a refusal at the line in `line_out`
static unsigned int bitmap_statements_read(const Reddo2dFontBitmapCfg *args, BitmapRead *read, int counted)
{
    Reddo2dFontBitmap *const font = args->font;
    unsigned int answer = REDDO2D_READ;
    unsigned int at = 0u;
    int headed = 0;
    *args->line_out = 0u;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        at = line.next;
        *args->line_out += 1u;
        answer = statement_words_split(line.text, line.length, read->words, &read->count);
        if ((answer != REDDO2D_READ) || (read->count == 0u) || (read->words[0].text[0] == ';'))
        {
            continue;
        }
        if (!headed)
        {
            headed = 1;
            answer = statement_word_is(read->words[0], FONT_TEXT_ROOT) ? REDDO2D_READ : REDDO2D_NO_HEAD;
            continue;
        }
        const int glyph = statement_word_is(read->words[0], "char");
        const int kerning = statement_word_is(read->words[0], "kerning");
        if (counted)
        {
            font->glyphs_count += glyph ? 1u : 0u;
            font->kernings_count += kerning ? 1u : 0u;
        }
        else if (glyph || kerning)
        {
            answer = glyph ? bitmap_char_read(read) : bitmap_kerning_read(read);
        }
        else if (statement_word_is(read->words[0], "info"))
        {
            double smooth = 1.0;
            answer = bitmap_real(read, "size", &font->size);
            answer = (answer == REDDO2D_READ) ? bitmap_number(read, "smooth", 0.0, 1.0, &smooth) : answer;
            font->smooth = (smooth != 0.0) ? 1u : 0u;
        }
        else if (statement_word_is(read->words[0], "common"))
        {
            answer = bitmap_common_read(read);
        }
        else if (statement_word_is(read->words[0], "page"))
        {
            answer = bitmap_page_read(read);
        }
    }
    return ((answer == REDDO2D_READ) && !headed) ? REDDO2D_NO_HEAD : answer;
}

// The tables of `font` sorted and checked. The answer is REDDO2D_READ, or a refusal
static unsigned int bitmap_tables_ended(Reddo2dFontBitmap *font, const CellOwner *owner)
{
    const unsigned int same =
        statement_sorted(font->glyphs, font->glyphs_count, EMBED_SIZEOF(*font->glyphs), bitmap_glyph_order, owner);
    // a second kerning of one pair changes nothing for the find
    const unsigned int pairs = statement_sorted(font->kernings, font->kernings_count, EMBED_SIZEOF(*font->kernings),
                                                bitmap_kerning_order, owner);
    unsigned int answer = ((same == REDDO2D_NONE) || (pairs == REDDO2D_NONE))
                              ? REDDO2D_NO_CELL
                              : ((same != 0u) ? REDDO2D_TWICE : REDDO2D_READ);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < font->glyphs_count); at += 1u)
    {
        const Reddo2dFontGlyph *const glyph = &font->glyphs[at];
        const int empty = (glyph->width == 0u) || (glyph->height == 0u);
        answer = (empty || (glyph->page < font->pages_count)) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
    }
    // a size below 0 is one that BMFont matches to the height of a character
    font->size = (font->size < 0.0f) ? -font->size : font->size;
    font->size = (font->size != 0.0f) ? font->size : font->line_height;
    return ((answer == REDDO2D_READ) && !(font->size > 0.0f)) ? REDDO2D_RANGE : answer;
}

unsigned int reddo2d_font_bitmap_read(const Reddo2dFontBitmapCfg *args)
{
    Reddo2dFontBitmap *const font = args->font;
    BitmapRead read = {.font = font};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = font, .val = 0, .bytes = EMBED_SIZEOF(*font));
    font->smooth = 1u;
    font->ratio = 1.0f;
    unsigned int answer = bitmap_statements_read(args, &read, 1);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // a record needs a line of the text, and thus the bytes of the tables are far inside a size
    const embed_word glyphs = (embed_word)font->glyphs_count * EMBED_SIZEOF(*font->glyphs);
    const embed_word kernings = (embed_word)font->kernings_count * EMBED_SIZEOF(*font->kernings);
    // the read puts a character that no text asks for into the one record more
    const embed_word spare = EMBED_SIZEOF(*font->glyphs) + EMBED_SIZEOF(*font->kernings);
    font->cell = g_platform_guard->persistent_buf_alloc(glyphs + kernings + spare, args->owner);
    if (font->cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // both records have the alignment of a word of 64 bits, and the size of the first is a multiple of it
    font->glyphs = (Reddo2dFontGlyph *)font->cell;
    font->kernings = (Reddo2dFontKerning *)(void *)(font->glyphs + font->glyphs_count + 1u);
    font->glyphs_count = 0u;
    font->kernings_count = 0u;
    answer = bitmap_statements_read(args, &read, 0);
    answer = (answer == REDDO2D_READ) ? bitmap_tables_ended(font, args->owner) : answer;
    if (answer != REDDO2D_READ)
    {
        reddo2d_font_bitmap_ended(args);
    }
    return answer;
}

void reddo2d_font_bitmap_sized(const Reddo2dFontBitmapCfg *args)
{
    Reddo2dFontBitmap *const font = args->font;
    // a size is a few thousand pixels at most, which a float holds whole
    font->ratio = (float)args->size / font->size;
    font->baseline = (embed_i32)arith_round_f32(font->base * font->ratio);
    for (unsigned int at = 0u; at < font->glyphs_count; at += 1u)
    {
        font->glyphs[at].used = 0u;
    }
}

unsigned int reddo2d_font_bitmap_found(const Reddo2dFontBitmapCfg *args)
{
    const Reddo2dFontBitmap *const font = args->font_read;
    unsigned int low = 0u;
    unsigned int high = font->glyphs_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = font->glyphs[middle].id < args->code;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return ((low < font->glyphs_count) && (font->glyphs[low].id == args->code)) ? low : REDDO2D_NONE;
}

unsigned int reddo2d_font_bitmap_asked(const Reddo2dFontBitmapCfg *args)
{
    Reddo2dFontBitmap *const font = args->font;
    const unsigned int low =
        EMBED_CALL(reddo2d_font_bitmap_found, Reddo2dFontBitmapCfg, .font_read = font, .code = args->code);
    if (low == REDDO2D_NONE)
    {
        return REDDO2D_NONE;
    }
    Reddo2dFontGlyph *const glyph = &font->glyphs[low];
    const float across = arith_round_f32((float)glyph->width * font->ratio);
    const float down = arith_round_f32((float)glyph->height * font->ratio);
    glyph->used = 1u;
    // the read holds each side and each offset inside BITMAP_SIDE, and the ratio is that of two sizes of a font
    glyph->advance = (embed_i32)arith_round_f32(glyph->xadvance * font->ratio * 65536.0f);
    glyph->drawn_width = (glyph->width == 0u) ? 0u : ((across < 1.0f) ? 1u : (unsigned int)across);
    glyph->drawn_height = (glyph->height == 0u) ? 0u : ((down < 1.0f) ? 1u : (unsigned int)down);
    glyph->left = (embed_i32)arith_round_f32(glyph->xoffset * font->ratio);
    glyph->top = font->baseline - (embed_i32)arith_round_f32(glyph->yoffset * font->ratio);
    return low;
}

embed_i32 reddo2d_font_bitmap_kerned(const Reddo2dFontBitmapCfg *args)
{
    const Reddo2dFontBitmap *const font = args->font_read;
    if (args->before == REDDO2D_NONE)
    {
        return 0;
    }
    const embed_u64 pair = ((embed_u64)font->glyphs[args->before].id << 32u) | font->glyphs[args->glyph].id;
    unsigned int low = 0u;
    unsigned int high = font->kernings_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = font->kernings[middle].pair < pair;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const int found = (low < font->kernings_count) && (font->kernings[low].pair == pair);
    // the read holds the amount inside BITMAP_SIDE
    return found ? (embed_i32)arith_round_f32(font->kernings[low].amount * font->ratio * 65536.0f) : 0;
}

// The pixel `pixel` of a page as one of the image of a character, with its colors multiplied by its alpha
static Color bitmap_pixel(Color pixel, unsigned int form, unsigned int channel)
{
    const embed_u32 alone = (channel == 1u)   ? BLUE_OF(pixel)
                            : (channel == 2u) ? GREEN_OF(pixel)
                            : (channel == 4u) ? RED_OF(pixel)
                                              : ALPHA_OF(pixel);
    const int colored = (form == REDDO2D_FONT_COLORED) || ((form == REDDO2D_FONT_PACKED) && (channel == 15u));
    const embed_u32 alpha = colored ? ALPHA_OF(pixel) : ((form == REDDO2D_FONT_GREY) ? RED_OF(pixel) : alone);
    const embed_u32 color = colored ? pixel : 0xffffffffu;
    // x * alpha + 128, then (p + (p >> 8)) >> 8, which rounds x * alpha / 255 as the compositor does
    embed_u32 red_blue = ((color & 0x00ff00ffu) * alpha) + 0x00800080u;
    red_blue = ((red_blue + ((red_blue >> 8u) & 0x00ff00ffu)) >> 8u) & 0x00ff00ffu;
    embed_u32 green = ((color & 0x0000ff00u) * alpha) + 0x00008000u;
    green = ((green + ((green >> 8u) & 0x0000ff00u)) >> 8u) & 0x0000ff00u;
    return (alpha << 24u) | red_blue | green;
}

// The box of `glyph` out of its page into `spare`, and then at its size to its place among the images of `font`
static void bitmap_glyph_drawn(const Reddo2dFontBitmap *font, const Reddo2dFontGlyph *glyph, Color *spare)
{
    const Raster *const page = &font->pages[glyph->page];
    Color *const out = &font->drawn[glyph->place];
    const int same = (glyph->drawn_width == glyph->width) && (glyph->drawn_height == glyph->height);
    Color *const taken = same ? out : spare;
    for (unsigned int row = 0u; row < glyph->height; row += 1u)
    {
        const Color *const from = &page->pixels[((embed_u64)(glyph->y + row) * page->width) + glyph->x];
        for (unsigned int column = 0u; column < glyph->width; column += 1u)
        {
            taken[((embed_u64)row * glyph->width) + column] = bitmap_pixel(from[column], font->form, glyph->channel);
        }
    }
    if (!same)
    {
        const Raster source = {.width = glyph->width, .height = glyph->height, .pixels = spare};
        Raster target = {.width = glyph->drawn_width, .height = glyph->drawn_height, .pixels = out};
        // a font of hard pixels keeps them, and the mean or the cubic is for a smooth one
        (void)EMBED_CALL(raster_resample.put, RasterResampledCfg, .target = &target, .source = &source,
                         .way = (font->smooth != 0u) ? RASTER_RESAMPLED_AUTO : RASTER_RESAMPLED_NEAREST);
    }
}

unsigned int reddo2d_font_bitmap_drawn(const Reddo2dFontBitmapCfg *args)
{
    Reddo2dFontBitmap *const font = args->font;
    embed_u64 pixels = 0ULL;
    embed_u64 most = 0ULL;
    unsigned int answer = REDDO2D_READ;
    g_platform_guard->buf_release(font->drawn, args->owner);
    font->drawn = EMBED_NULL;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < font->glyphs_count); at += 1u)
    {
        Reddo2dFontGlyph *const glyph = &font->glyphs[at];
        if ((glyph->used == 0u) || (glyph->width == 0u) || (glyph->height == 0u))
        {
            continue;
        }
        const Raster *const page = &font->pages[glyph->page];
        const embed_u64 own = (embed_u64)glyph->width * glyph->height;
        const int held = (page->pixels != EMBED_NULL) && ((glyph->x + glyph->width) <= page->width) &&
                         ((glyph->y + glyph->height) <= page->height);
        glyph->place = pixels;
        pixels += (embed_u64)glyph->drawn_width * glyph->drawn_height;
        most = (own > most) ? own : most;
        answer = held ? ((pixels <= BITMAP_PIXELS) ? REDDO2D_READ : REDDO2D_TOO_LARGE) : REDDO2D_RANGE;
    }
    if ((answer != REDDO2D_READ) || (pixels == 0ULL))
    {
        return answer;
    }
    // the bounds of a page and of the images hold the bytes of both cells inside a size
    font->drawn =
        (Color *)g_platform_guard->persistent_buf_alloc((embed_word)(pixels * EMBED_SIZEOF(Color)), args->owner);
    Color *const spare =
        (Color *)g_platform_guard->temporary_buf_alloc((embed_word)(most * EMBED_SIZEOF(Color)), args->owner);
    answer = ((font->drawn != EMBED_NULL) && (spare != EMBED_NULL)) ? REDDO2D_READ : REDDO2D_NO_CELL;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < font->glyphs_count); at += 1u)
    {
        const Reddo2dFontGlyph *const glyph = &font->glyphs[at];
        if ((glyph->used != 0u) && (glyph->width != 0u) && (glyph->height != 0u))
        {
            bitmap_glyph_drawn(font, glyph, spare);
        }
    }
    if (spare != EMBED_NULL)
    {
        g_platform_guard->buf_release(spare, args->owner);
    }
    return answer;
}

void reddo2d_font_bitmap_over(const Reddo2dFontBitmapCfg *args)
{
    const Reddo2dFontBitmap *const font = args->font_read;
    const Reddo2dFontGlyph *const glyph = &font->glyphs[args->glyph];
    const Raster *const raster = args->raster;
    // a side of an image and of a raster is far inside an int
    const embed_i32 width = (embed_i32)glyph->drawn_width;
    const embed_i32 height = (embed_i32)glyph->drawn_height;
    const embed_i32 clip_right = args->clip.x + args->clip.width;
    const embed_i32 clip_foot = args->clip.y + args->clip.height;
    const embed_i32 raster_right = (embed_i32)raster->width;
    const embed_i32 raster_foot = (embed_i32)raster->height;
    const embed_i32 most_right = (clip_right < raster_right) ? clip_right : raster_right;
    const embed_i32 most_foot = (clip_foot < raster_foot) ? clip_foot : raster_foot;
    const embed_i32 least_left = (args->clip.x > 0) ? args->clip.x : 0;
    const embed_i32 least_top = (args->clip.y > 0) ? args->clip.y : 0;
    const embed_i32 left = (args->x > least_left) ? args->x : least_left;
    const embed_i32 top = (args->y > least_top) ? args->y : least_top;
    const embed_i32 right = ((args->x + width) < most_right) ? (args->x + width) : most_right;
    const embed_i32 foot = ((args->y + height) < most_foot) ? (args->y + height) : most_foot;
    if ((font->drawn == EMBED_NULL) || (right <= left))
    {
        return;
    }
    for (embed_i32 row = top; row < foot; row += 1)
    {
        // the box is inside the raster and the image, and thus each place is not below 0
        const Color *const from = &font->drawn[glyph->place + ((embed_u64)(row - args->y) * glyph->drawn_width) +
                                               (embed_u64)(left - args->x)];
        EMBED_CALL(compositor_blend.over, CompositorOverCfg,
                   .target = &raster->pixels[((embed_u64)row * raster->width) + (embed_u64)left], .source = from,
                   .count = (embed_u32)(right - left));
    }
}

void reddo2d_font_bitmap_ended(const Reddo2dFontBitmapCfg *args)
{
    Reddo2dFontBitmap *const font = args->font;
    for (unsigned int page = 0u; page < REDDO2D_FONT_PAGES; page += 1u)
    {
        g_platform_guard->buf_release(font->pages[page].pixels, args->owner);
        font->pages[page] = (Raster){0};
    }
    g_platform_guard->buf_release(font->drawn, args->owner);
    g_platform_guard->buf_release(font->cell, args->owner);
    font->drawn = EMBED_NULL;
    font->cell = EMBED_NULL;
    font->glyphs = EMBED_NULL;
    font->kernings = EMBED_NULL;
    font->glyphs_count = 0u;
    font->kernings_count = 0u;
}

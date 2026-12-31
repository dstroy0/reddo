// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_sheet.c: the sprite sheets. The export puts the frames on one picture and writes a JSON beside it, with the
// keys that Aseprite gives. The import cuts a picture into frames again
#include "pixel_sheet_internal.h"

#include "codecs/zip/zip.h"
#include "memoria_operor/memoria_operor.h"

// the size of a part on the sheet, with the padding inside it
static void part_size(const PixelSheet *sheet, const SheetPart *part, int *width, int *height)
{
    const int more = (int)((sheet->inner * 2u) + (sheet->extrude * 2u));
    *width = part->kept.width + more;
    *height = part->kept.height + more;
}

// the parts at their places by rows or by columns, `per` of them in each, and the size of the sheet
static void parts_lined(const PixelSheet *sheet, SheetPart *part, unsigned int count, int *wide, int *tall)
{
    const int down_first = sheet->type == PIXEL_SHEET_COLUMNS;
    const unsigned int per = (sheet->type == PIXEL_SHEET_STRIP) ? count : ((sheet->per != 0u) ? sheet->per : count);
    int x = (int)sheet->border;
    int y = (int)sheet->border;
    int line = 0;
    unsigned int put = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if (part[at].same != at)
        {
            continue;
        }
        int width = 0;
        int height = 0;
        part_size(sheet, &part[at], &width, &height);
        if ((put != 0u) && ((put % per) == 0u))
        {
            if (down_first)
            {
                x += line + (int)sheet->gap;
                y = (int)sheet->border;
            }
            else
            {
                y += line + (int)sheet->gap;
                x = (int)sheet->border;
            }
            line = 0;
        }
        part[at].x = x;
        part[at].y = y;
        const int right = x + width + (int)sheet->border;
        const int bottom = y + height + (int)sheet->border;
        *wide = (right > *wide) ? right : *wide;
        *tall = (bottom > *tall) ? bottom : *tall;
        const int thick = down_first ? width : height;
        line = (thick > line) ? thick : line;
        x += down_first ? 0 : (width + (int)sheet->gap);
        y += down_first ? (height + (int)sheet->gap) : 0;
        put += 1u;
    }
}

// The parts at places that leave little room between them: the tallest first, each on the first shelf that has room
static int parts_packed(const PixelSheet *sheet, SheetPart *part, unsigned int count, int *wide, int *tall)
{
    unsigned int *const order = (unsigned int *)pixel_work(count * EMBED_SIZEOF(unsigned int));
    // a shelf for each part at the most: its top, its height and its first free place
    int *const shelf = (int *)pixel_work(3ULL * count * EMBED_SIZEOF(int));
    if ((order == EMBED_NULL) || (shelf == EMBED_NULL))
    {
        pixel_cell_free(order);
        pixel_cell_free(shelf);
        return 0;
    }
    unsigned long long area = 0ULL;
    int widest = 0;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        int width = 0;
        int height = 0;
        part_size(sheet, &part[at], &width, &height);
        area += (part[at].same == at)
                    ? ((unsigned long long)(width + (int)sheet->gap) * (unsigned long long)(height + (int)sheet->gap))
                    : 0ULL;
        widest = (width > widest) ? width : widest;
        unsigned int put = at;
        for (; (put > 0u) && (part[order[put - 1u]].kept.height < part[at].kept.height); put -= 1u)
        {
            order[put] = order[put - 1u];
        }
        order[put] = at;
    }
    int side = 1;
    while ((side < widest) || (((unsigned long long)side * (unsigned long long)side) < area))
    {
        side *= 2;
    }
    unsigned int shelves = 0u;
    int top = (int)sheet->border;
    for (unsigned int next = 0u; next < count; next += 1u)
    {
        SheetPart *const put = &part[order[next]];
        if (put->same != order[next])
        {
            continue;
        }
        int width = 0;
        int height = 0;
        part_size(sheet, put, &width, &height);
        unsigned int at = 0u;
        while ((at < shelves) &&
               ((height > shelf[(3u * at) + 1u]) || ((shelf[(3u * at) + 2u] + width) > (side + (int)sheet->border))))
        {
            at += 1u;
        }
        if (at == shelves)
        {
            shelf[3u * at] = top;
            shelf[(3u * at) + 1u] = height;
            shelf[(3u * at) + 2u] = (int)sheet->border;
            top += height + (int)sheet->gap;
            shelves += 1u;
        }
        put->x = shelf[(3u * at) + 2u];
        put->y = shelf[3u * at];
        shelf[(3u * at) + 2u] += width + (int)sheet->gap;
        const int right = put->x + width + (int)sheet->border;
        const int bottom = put->y + height + (int)sheet->border;
        *wide = (right > *wide) ? right : *wide;
        *tall = (bottom > *tall) ? bottom : *tall;
    }
    pixel_cell_free(order);
    pixel_cell_free(shelf);
    return 1;
}

// The picture of a part drawn into `canvas`, which has the size of the sprite. One canvas serves each part in its turn
static void part_drawn(const PixelSprite *sprite, const SheetPart *part, PixelImage *canvas)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = canvas->pixels, .val = 0u,
               .bytes = (embed_word)canvas->width * canvas->height * EMBED_SIZEOF(embed_u32));
    Raster out = {.width = canvas->width, .height = canvas->height, .pixels = canvas->pixels};
    pixel_render(sprite, part->frame, EMBED_NULL, part->layer, &out,
                 (Rect){0, 0, (int)canvas->width, (int)canvas->height});
}

// The first of the `count` parts with the pixels of `canvas`, or `count` where none has them. The checksum finds each
// part that can have them, and that part drawn into `other` decides
static unsigned int part_same(const PixelSprite *sprite, const SheetPart *part, unsigned int count, unsigned int check,
                              const PixelImage *canvas, PixelImage *other)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if ((part[at].same != at) || (part[at].check != check))
        {
            continue;
        }
        part_drawn(sprite, &part[at], other);
        if (pixel_image_equal(other, canvas))
        {
            return at;
        }
    }
    return count;
}

// The parts drawn on the sheet, with the pixels at the sides of each repeated for `extrude` pixels
static PixelImage *sheet_drawn(const PixelSprite *sprite, const PixelSheet *sheet, const SheetPart *part,
                               unsigned int count, PixelImage *canvas, int width, int height)
{
    PixelImage *const made = pixel_image_work((unsigned int)width, (unsigned int)height, 0u);
    const int out = (int)sheet->extrude;
    for (unsigned int at = 0u; (made != EMBED_NULL) && (at < count); at += 1u)
    {
        if (part[at].same != at)
        {
            continue;
        }
        part_drawn(sprite, &part[at], canvas);
        const Rect kept = part[at].kept;
        for (int y = -out; y < (kept.height + out); y += 1)
        {
            for (int x = -out; x < (kept.width + out); x += 1)
            {
                const int from_x = (x < 0) ? 0 : ((x >= kept.width) ? (kept.width - 1) : x);
                const int from_y = (y < 0) ? 0 : ((y >= kept.height) ? (kept.height - 1) : y);
                const int to_x = part[at].x + (int)sheet->inner + out + x;
                const int to_y = part[at].y + (int)sheet->inner + out + y;
                made->pixels[((embed_word)to_y * made->width) + (embed_word)to_x] =
                    pixel_image_at(canvas, kept.x + from_x, kept.y + from_y, 0u);
            }
        }
    }
    return made;
}

// the sheet as a file of PNG at its scale: 1, or 0 where it did not go
static int sheet_put(const PixelSprite *sprite, const PixelSheet *sheet, const SheetPart *part, unsigned int count,
                     PixelImage *canvas, int width, int height)
{
    PixelImage *made = sheet_drawn(sprite, sheet, part, count, canvas, width, height);
    if ((made != EMBED_NULL) && (sheet->scale > 1u))
    {
        PixelImage *const sized = pixel_image_sized(made, sheet->scale);
        pixel_image_free(made);
        made = sized;
    }
    if (made == EMBED_NULL)
    {
        return 0;
    }
    const Raster raster = {.width = made->width, .height = made->height, .pixels = made->pixels};
    const int written = pixel_png_written(sheet->image, &raster);
    pixel_image_free(made);
    return written;
}

int pixel_sheet_written(const PixelSprite *sprite, const PixelSheet *wanted)
{
    PixelSheet sheet = *wanted;
    sheet.scale = (wanted->scale != 0u) ? wanted->scale : 1u;
    unsigned int from = 0u;
    unsigned int to = sprite->frames - 1u;
    if (sheet.tag < sprite->tags)
    {
        from = sprite->tag[sheet.tag].from;
        to = sprite->tag[sheet.tag].to;
    }
    const unsigned int splits = (sheet.split_layers != 0u) ? sprite->layers : 1u;
    const unsigned int room = splits * (to - from + 1u);
    SheetPart *const part = (SheetPart *)pixel_work(room * EMBED_SIZEOF(SheetPart));
    PixelImage *const canvas = pixel_image_work(sprite->width, sprite->height, 0u);
    PixelImage *const other = (sheet.merge != 0u) ? pixel_image_work(sprite->width, sprite->height, 0u) : EMBED_NULL;
    int whole = (part != EMBED_NULL) && (canvas != EMBED_NULL) && ((sheet.merge == 0u) || (other != EMBED_NULL));
    unsigned int count = 0u;
    for (unsigned int split = 0u; whole && (split < splits); split += 1u)
    {
        const int layered = sheet.split_layers != 0u;
        if (layered &&
            ((sprite->layer[split].type == PIXEL_LAYER_GROUP) || !pixel_layer_has(sprite, split, PIXEL_VISIBLE)))
        {
            continue;
        }
        for (unsigned int frame = from; frame <= to; frame += 1u)
        {
            SheetPart *const put = &part[count];
            *put = (SheetPart){.frame = frame, .layer = layered ? split : PIXEL_NONE, .same = count};
            put->kept = (Rect){0, 0, (int)sprite->width, (int)sprite->height};
            if ((sheet.trim != 0u) || (sheet.merge != 0u))
            {
                part_drawn(sprite, put, canvas);
            }
            if (sheet.trim != 0u)
            {
                const Rect box = pixel_image_bounds(canvas, 0u);
                put->kept = (box.width != 0) ? box : (Rect){0, 0, 1, 1};
            }
            if (sheet.merge != 0u)
            {
                // Explicit cast keeps the 32 bits that the checksum has
                put->check = (unsigned int)zip_crc32((const unsigned char *)canvas->pixels,
                                                     (unsigned long long)canvas->width * canvas->height * 4ULL);
                put->same = part_same(sprite, part, count, put->check, canvas, other);
            }
            count += 1u;
        }
    }
    int width = 1;
    int height = 1;
    if (whole && (sheet.type == PIXEL_SHEET_PACKED))
    {
        whole = parts_packed(&sheet, part, count, &width, &height);
    }
    else if (whole)
    {
        parts_lined(&sheet, part, count, &width, &height);
    }
    whole = whole && ((sheet.image == EMBED_NULL) || sheet_put(sprite, &sheet, part, count, canvas, width, height));
    whole =
        whole && ((sheet.data == EMBED_NULL) || pixel_sheet_data_written(sprite, &sheet, part, count, width, height));
    pixel_image_free(other);
    pixel_image_free(canvas);
    pixel_cell_free(part);
    return whole;
}

PixelSprite *pixel_sheet_read(const PixelSprite *sprite, Rect cell, int gap_x, int gap_y, unsigned int columns,
                              unsigned int partial)
{
    if ((cell.width <= 0) || (cell.height <= 0) || (gap_x < 0) || (gap_y < 0))
    {
        return EMBED_NULL;
    }
    PixelImage *const canvas = pixel_flat(sprite, 0u);
    if (canvas == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const int over_x = (partial != 0u) ? 1 : cell.width;
    const int over_y = (partial != 0u) ? 1 : cell.height;
    unsigned int across = 0u;
    for (int x = cell.x; (x + over_x) <= (int)sprite->width; x += cell.width + gap_x)
    {
        across += 1u;
    }
    unsigned int down = 0u;
    for (int y = cell.y; (y + over_y) <= (int)sprite->height; y += cell.height + gap_y)
    {
        down += 1u;
    }
    // the columns go one after the other where `columns` is 1
    const unsigned int frames = across * down;
    PixelSprite *const made =
        (frames != 0u) ? pixel_sprite_plain((unsigned int)cell.width, (unsigned int)cell.height, PIXEL_RGB, frames)
                       : EMBED_NULL;
    for (unsigned int frame = 0u; (made != EMBED_NULL) && (frame < frames); frame += 1u)
    {
        const unsigned int column = (columns != 0u) ? (frame / down) : (frame % across);
        const unsigned int row = (columns != 0u) ? (frame % down) : (frame / across);
        const Rect part = {cell.x + ((int)column * (cell.width + gap_x)), cell.y + ((int)row * (cell.height + gap_y)),
                           cell.width, cell.height};
        PixelImage *const cut = pixel_image_part(canvas, part, 0u);
        const Rect box = (cut != EMBED_NULL) ? pixel_image_bounds(cut, 0u) : (Rect){0, 0, 0, 0};
        if (box.width != 0)
        {
            pixel_cel_put(made, 0u, frame, pixel_image_part(cut, box, 0u), box.x, box.y);
        }
        pixel_image_free(cut);
    }
    pixel_image_free(canvas);
    if (made != EMBED_NULL)
    {
        pixel_copy(made->palette, sprite->palette, PIXEL_COLORS * EMBED_SIZEOF(Color));
        made->colors = sprite->colors;
        if (sprite->mode != PIXEL_RGB)
        {
            (void)pixel_mode_changed(made, sprite->mode, PIXEL_DITHER_NONE, 0u);
        }
    }
    return made;
}

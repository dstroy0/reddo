// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_ase.c: a sprite from a file of Aseprite, and a sprite as such a file. The tables of the import of reddo2d read
// the file (aseprite_internal.h), and this takes the pixels out of them. The properties of a user data and an external
// file have no place in a sprite of the studio, and a save leaves them out.
//
// The ruleset `aseprite` has the fields of each chunk (rulesets/aseprite.rrs). The write gives a value for each field
// in the order of that file. The ruleset gives the bytes of the field, its zeros and whether it is there
#include "pixel.h"

#include "../reddo2d/aseprite_internal.h"
#include "../reddo2d/sprite_text_internal.h"
#include "codecs/deflate/deflate.h"
#include "codecs/inflate/inflate.h"

// the bytes of the header of a file and of the head of its frames
#define ASE_FILE_HEAD 128u
#define ASE_FRAME_HEAD 16u
// the bytes of a tilemap cel from its count of bits to its data
#define ASE_MAP_HEAD 28u
// the bytes from the start of a chunk to the text of its name
#define ASE_LAYER_TO_NAME 24u
#define ASE_SLICE_TO_NAME 20u
// the user data of a chunk: a text and a color
#define ASE_NOTE_TEXT 1u
#define ASE_NOTE_COLOR 2u
#define ASE_CHUNK_PROFILE 0x2007u

// ---- the read ----

static unsigned int short_at(const unsigned char *bytes)
{
    // the mask keeps the 16 bits of the number
    return (unsigned int)(pixel_load(bytes, 0ULL) & 0xffffULL);
}

static embed_u32 word_at(const unsigned char *bytes)
{
    // the cast keeps the 32 bits of the number
    return (embed_u32)pixel_load(bytes, 0ULL);
}

// the text of a file, `length` bytes at `at`, cut to the room of a name, whose bytes are 0
static void text_put(char *to, unsigned int room, const Aseprite *ase, unsigned int at, unsigned int length)
{
    pixel_copy(to, ase->bytes + at, (length < room) ? length : (room - 1u));
}

// `count` pixels of a file with the depth `depth` as words
static void pixels_read(embed_u32 *to, const unsigned char *bytes, unsigned int depth, embed_word count)
{
    switch (depth)
    {
    case 32u:
        pixel_colors_widened(to, bytes, count);
        return;
    case 16u:
        pixel_grays_widened(to, bytes, count);
        return;
    default:
        pixel_lanes_widened(to, bytes, count);
        return;
    }
}

// The `size` bytes at `at` of the file as `count` pixels of `each` bytes in a cell, which the caller frees. Data with
// a fault gives the pixels before the fault, and the others stay 0
static unsigned char *data_read(const Aseprite *ase, unsigned int at, unsigned int size, unsigned long long bytes,
                                int packed)
{
    unsigned char *const made = (unsigned char *)pixel_work(bytes);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    if (!packed)
    {
        pixel_copy(made, ase->bytes + at, (size < bytes) ? size : bytes);
        return made;
    }
    const EngineBytesRequest request = {.in = ase->bytes + at, .in_bytes = size, .out = made, .out_capacity = bytes};
    if (inflate_zlib_decode(&request) == ENGINE_BYTES_ERROR)
    {
        (void)inflate_zlib_part(&request);
    }
    return made;
}

// the image of a cel, with `empty` as the word of its empty pixels
static PixelImage *image_read(const Aseprite *ase, const AseCel *cel, embed_u32 empty)
{
    const unsigned int each = ase->depth / 8u;
    const unsigned long long count = (unsigned long long)cel->width * cel->height;
    PixelPlain *const plain = pixel_plain_work(cel->width, cel->height);
    unsigned char *const bytes =
        (plain != EMBED_NULL) ? data_read(ase, cel->data_at, cel->data_size, count * each, cel->image == ASE_CEL_ZLIB)
                              : EMBED_NULL;
    if (bytes == EMBED_NULL)
    {
        pixel_cell_free(plain);
        return EMBED_NULL;
    }
    pixels_read(plain->pixels, bytes, ase->depth, count);
    pixel_cell_free(bytes);
    PixelImage *const image = pixel_plain_filed(plain, empty);
    pixel_cell_free(plain);
    return image;
}

static PixelImage *map_read(const Aseprite *ase, const AseCel *cel)
{
    const unsigned long long count = (unsigned long long)cel->width * cel->height;
    PixelImage *const image =
        (cel->data_size > ASE_MAP_HEAD) ? pixel_image_made(cel->width, cel->height, 0u) : EMBED_NULL;
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const unsigned char *const head = ase->bytes + cel->data_at;
    const unsigned int each = short_at(head) / 8u;
    const embed_u32 id_mask = word_at(head + 2);
    const embed_u32 x_mask = word_at(head + 6);
    const embed_u32 y_mask = word_at(head + 10);
    const embed_u32 d_mask = word_at(head + 14);
    unsigned char *const bytes =
        ((each == 1u) || (each == 2u) || (each == 4u))
            ? data_read(ase, cel->data_at + ASE_MAP_HEAD, cel->data_size - ASE_MAP_HEAD, count * each, 1)
            : EMBED_NULL;
    for (unsigned long long at = 0ULL; (bytes != EMBED_NULL) && (at < count); at += 1ULL)
    {
        // a tile has 32 bits at most, and the shift is 0, 16 or 24
        const embed_u32 tile = (embed_u32)pixel_load(bytes, at * each) & (0xffffffffu >> (32u - (8u * each)));
        // a side of a tilemap fits an int
        const embed_u32 word = (tile & id_mask & PIXEL_TILE_ID) | (((tile & x_mask) != 0u) ? PIXEL_TILE_X : 0u) |
                               (((tile & y_mask) != 0u) ? PIXEL_TILE_Y : 0u) |
                               (((tile & d_mask) != 0u) ? PIXEL_TILE_D : 0u);
        pixel_image_put(image, (int)(at % cel->width), (int)(at / cel->width), word);
    }
    pixel_cell_free(bytes);
    return pixel_image_whole(image);
}

// the user data of the chunk at the byte `of`, the one `skip` after the first, into `note`
static void note_read(const Aseprite *ase, unsigned int of, unsigned int skip, PixelNote *note)
{
    unsigned int seen = 0u;
    for (unsigned int at = 0u; at < ase->count.chunks; at += 1u)
    {
        const AseChunk *const chunk = &ase->chunks[at];
        if ((chunk->type != ASE_CHUNK_USER_DATA) || (chunk->of != of))
        {
            continue;
        }
        if (seen != skip)
        {
            seen += 1u;
            continue;
        }
        const unsigned char *const bytes = ase->bytes + chunk->at;
        const unsigned int size = chunk->size;
        const embed_u32 flags = (size >= 4u) ? word_at(bytes) : 0u;
        unsigned int place = 4u;
        if (((flags & ASE_NOTE_TEXT) != 0u) && ((place + 2u) <= size))
        {
            const unsigned int length = short_at(bytes + place);
            if ((place + 2u + length) <= size)
            {
                text_put(note->text, PIXEL_TEXT, ase, chunk->at + place + 2u, length);
            }
            place += 2u + length;
        }
        if (((flags & ASE_NOTE_COLOR) != 0u) && ((place + 4u) <= size))
        {
            pixel_colors_widened(&note->color, bytes + place, 1u);
        }
        return;
    }
}

static int layers_read(PixelSprite *sprite, const Aseprite *ase)
{
    if (!pixel_layers_opened(sprite, 0u, ase->count.layers))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < sprite->layers; at += 1u)
    {
        const AseLayer *const from = &ase->layers[at];
        PixelLayer to = pixel_layer(sprite, at);
        to.type = (from->type <= PIXEL_LAYER_TILEMAP) ? from->type : PIXEL_LAYER_IMAGE;
        to.flags = from->flags;
        to.level = from->level;
        to.blend = from->blend;
        const int counts = ((ase->flags & ASE_FILE_OPACITY) != 0u) &&
                           ((from->type != ASE_LAYER_GROUP) || ((ase->flags & ASE_FILE_GROUPS) != 0u));
        to.opacity = counts ? from->opacity : 255u;
        text_put(to.name, PIXEL_NAME, ase, from->name_at, from->name_length);
        note_read(ase, from->name_at - ASE_LAYER_TO_NAME, 0u, &to.note);
        for (unsigned int set = 0u; (to.type == PIXEL_LAYER_TILEMAP) && (set < ase->count.tilesets); set += 1u)
        {
            to.tileset = (ase->tilesets[set].id == from->tileset) ? set : to.tileset;
        }
        pixel_layer_put(sprite, at, &to);
    }
    return 1;
}

static int tilesets_read(PixelSprite *sprite, const Aseprite *ase)
{
    for (unsigned int at = 0u; at < ase->count.tilesets; at += 1u)
    {
        const AseTileset *const from = &ase->tilesets[at];
        PixelTileset to = {.width = from->width,
                           .height = from->height,
                           .count = (from->tiles != 0u) ? from->tiles : 1u,
                           .base = from->base};
        text_put(to.name, PIXEL_NAME, ase, from->name_at, from->name_length);
        to.image = pixel_image_made(to.width, to.height * to.count, pixel_clear_word(sprite));
        if (to.image == EMBED_NULL)
        {
            return 0;
        }
        const int inside = (from->flags & ASE_TILESET_INSIDE) != 0u;
        const unsigned int each = ase->depth / 8u;
        const unsigned long long count = (unsigned long long)to.image->width * to.image->height;
        unsigned char *const bytes =
            inside ? data_read(ase, from->data_at, from->data_size, count * each, 1) : EMBED_NULL;
        PixelPlain *const plain =
            (bytes != EMBED_NULL) ? pixel_plain_work(to.image->width, to.image->height) : EMBED_NULL;
        if (plain != EMBED_NULL)
        {
            pixels_read(plain->pixels, bytes, ase->depth, count);
            pixel_image_free(to.image);
            to.image = pixel_plain_filed(plain, pixel_clear_word(sprite));
        }
        pixel_cell_free(plain);
        pixel_cell_free(bytes);
        if ((to.image == EMBED_NULL) || !pixel_tileset_added(sprite, &to))
        {
            pixel_image_free(to.image);
            return 0;
        }
    }
    return 1;
}

static int cels_read(PixelSprite *sprite, const Aseprite *ase)
{
    for (unsigned int at = 0u; at < ase->count.cels; at += 1u)
    {
        const AseCel *const from = &ase->cels[at];
        PixelCel to = pixel_cel(sprite, from->layer, from->frame);
        if ((to.image != EMBED_NULL) || (pixel_layer(sprite, from->layer).type == PIXEL_LAYER_GROUP))
        {
            continue;
        }
        PixelImage *image = EMBED_NULL;
        if ((from->type == ASE_CEL_LINKED) && (from->link < from->frame))
        {
            PixelCel other = pixel_cel(sprite, from->layer, from->link);
            image = pixel_image_held(other.image);
            if (image != EMBED_NULL)
            {
                if (other.link == 0u)
                {
                    sprite->links += 1u;
                    other.link = sprite->links;
                    pixel_cel_changed(sprite, from->layer, from->link, &other);
                }
                to.link = other.link;
                to.x = other.x;
                to.y = other.y;
                to.opacity = other.opacity;
                to.z = other.z;
                to.image = image;
                note_read(ase, from->at, 0u, &to.note);
                pixel_cel_changed(sprite, from->layer, from->frame, &to);
            }
            continue;
        }
        if ((from->width != 0u) && (from->height != 0u))
        {
            image = (from->image == ASE_CEL_TILEMAP) ? map_read(ase, from)
                                                     : image_read(ase, from, pixel_clear_word(sprite));
        }
        const int map = from->image == ASE_CEL_TILEMAP;
        if ((image == EMBED_NULL) || (map != (pixel_layer(sprite, from->layer).type == PIXEL_LAYER_TILEMAP)))
        {
            pixel_image_free(image);
            continue;
        }
        to.image = image;
        to.x = from->x;
        to.y = from->y;
        to.z = from->z;
        to.opacity = from->opacity;
        note_read(ase, from->at, 0u, &to.note);
        pixel_cel_changed(sprite, from->layer, from->frame, &to);
    }
    return 1;
}

// the chunk of the tags, which the user data of each tag names
static unsigned int tags_chunk(const Aseprite *ase)
{
    // the first tag has its name 35 bytes after the start of the chunk
    return (ase->count.tags != 0u) ? (ase->tags[0].name_at - 35u) : 0u;
}

static int tags_read(PixelSprite *sprite, const Aseprite *ase)
{
    for (unsigned int at = 0u; at < ase->count.tags; at += 1u)
    {
        const AseTag *const from = &ase->tags[at];
        PixelTag to = {.from = from->from, .to = from->to, .direction = from->direction, .repeat = from->repeat};
        text_put(to.name, PIXEL_NAME, ase, from->name_at, from->name_length);
        // an early file has the color of a tag before its name, and a later one in its user data
        const embed_u32 color = word_at(ase->bytes + from->name_at - 6) | 0xff000000u;
        pixel_colors_widened(&to.note.color, &color, 1u);
        note_read(ase, tags_chunk(ase), at, &to.note);
        if (!pixel_tag_added(sprite, at, &to))
        {
            return 0;
        }
    }
    for (unsigned int at = 0u; at < ase->count.slices; at += 1u)
    {
        const AseSlice *const from = &ase->slices[at];
        unsigned int group = 0u;
        for (unsigned int key = 0u; key < from->keys; key += 1u)
        {
            const AseSliceKey *const read = &ase->slice_keys[from->key_first + key];
            PixelSlice to = {.frame = read->frame,
                             .flags = from->flags,
                             .box = {read->box[0], read->box[1], read->box[2], read->box[3]},
                             .center = {read->center[0], read->center[1], read->center[2], read->center[3]},
                             .pivot_x = read->pivot[0],
                             .pivot_y = read->pivot[1]};
            text_put(to.name, PIXEL_NAME, ase, from->name_at, from->name_length);
            note_read(ase, from->name_at - ASE_SLICE_TO_NAME, 0u, &to.note);
            if (!pixel_slice_added(sprite, sprite->slices, &to))
            {
                return 0;
            }
            // the keys of one slice are one group
            group = (key == 0u) ? sprite->groups : group;
            to.group = group;
            pixel_slice_put(sprite, sprite->slices - 1u, &to);
        }
    }
    return 1;
}

PixelSprite *pixel_ase_read(const unsigned char *bytes, unsigned long long length)
{
    Aseprite *const ase = (Aseprite *)pixel_work(EMBED_SIZEOF(Aseprite));
    if ((ase == EMBED_NULL) || (length < ASE_FILE_HEAD) || (length > 0xffffffffULL))
    {
        pixel_cell_free(ase);
        return EMBED_NULL;
    }
    unsigned int at = 0u;
    const Reddo2dAsepriteCfg args = {
        .bytes = bytes, .length = (unsigned int)length, .owner = PIXEL_OWNER, .at_out = &at};
    PixelSprite *sprite = EMBED_NULL;
    if (aseprite_read(ase, &args) == REDDO2D_READ)
    {
        const unsigned int mode = (ase->depth == 32u) ? PIXEL_RGB : ((ase->depth == 16u) ? PIXEL_GRAY : PIXEL_INDEXED);
        sprite = pixel_sprite_made(ase->width, ase->height, mode);
    }
    if (sprite != EMBED_NULL)
    {
        const unsigned int colors = short_at(bytes + 32);
        sprite->clear = (ase->clear_index < PIXEL_COLORS) ? ase->clear_index : 0u;
        sprite->colors = ((colors == 0u) || (colors > PIXEL_COLORS)) ? PIXEL_COLORS : colors;
        // a file with no palette takes the one that the studio gives it
        sprite->colors = (ase->count.palettes != 0u) ? sprite->colors : 0u;
        sprite->ratio_x = (bytes[34] != 0u) ? bytes[34] : 1u;
        sprite->ratio_y = (bytes[35] != 0u) ? bytes[35] : 1u;
        // a place of the grid has a sign, and its sides are 0 in a file with no grid
        sprite->grid = (Rect){(int)(embed_i16)short_at(bytes + 36), (int)(embed_i16)short_at(bytes + 38),
                              (int)short_at(bytes + 40), (int)short_at(bytes + 42)};
        sprite->grid.width = (sprite->grid.width != 0) ? sprite->grid.width : 16;
        sprite->grid.height = (sprite->grid.height != 0) ? sprite->grid.height : 16;
        aseprite_palette_set(ase, 0u);
        pixel_copy(sprite->palette, ase->palette, PIXEL_COLORS * EMBED_SIZEOF(Color));
        int whole = pixel_frames_opened(sprite, 0u, ase->count.frames) && layers_read(sprite, ase) &&
                    tilesets_read(sprite, ase) && cels_read(sprite, ase) && tags_read(sprite, ase);
        for (unsigned int frame = 0u; whole && (frame < sprite->frames); frame += 1u)
        {
            const unsigned int duration = ase->frames[frame].duration;
            pixel_duration_put(sprite, frame, (duration != 0u) ? duration : 100u);
        }
        note_read(ase, 0u, 0u, &sprite->note);
        whole = whole && (sprite->frames != 0u);
        if (!whole)
        {
            pixel_sprite_free(sprite);
            sprite = EMBED_NULL;
        }
    }
    aseprite_ended(ase, PIXEL_OWNER);
    pixel_cell_free(ase);
    return sprite;
}

// ---- the write ----

// the records of the header of a file and of a frame, which begin the ruleset
#define ASE_RECORD_SPRITE 0u
#define ASE_RECORD_FRAME 1u
// a tileset whose tile 0 is the empty one
#define ASE_TILESET_ZERO 4u
#define ASE_PROFILE_SRGB 1u

// The write of a file: its ruleset with the cell of it, and the bytes of the file. Then come the start of the open
// chunk and the count of the chunks of the frame. `failed` is 1 after an image that did not pack
typedef struct
{
    Reddo2dRules rules;
    void *cell;
    SpriteForm form;
    Reddo2dShadow *out;
    unsigned long long chunk;
    unsigned int chunks;
    int failed;
} AseWrite;

// a color with its bytes in the order of a file: red, green, blue and alpha
static embed_u32 color_bytes(Color color)
{
    return RED_OF(color) | (GREEN_OF(color) << 8u) | (BLUE_OF(color) << 16u) | (ALPHA_OF(color) << 24u);
}

// The fields of `record`, with `value` for each in the order of the ruleset. `name` is the text of its name, and
// `above` the flags of the record that holds it. A field of rows or of records is the last one, and its bytes are for
// the caller
static void record_put(const AseWrite *write, const Reddo2dRuleRecord *record, const embed_i64 *value, const char *name,
                       unsigned int above)
{
    Reddo2dShadow *const out = write->out;
    SpriteValues values = {.record = record, .above = above};
    unsigned int field = 0u;
    for (unsigned int at = 0u; at < record->rules; at += 1u)
    {
        const Reddo2dRule *const rule = &write->rules.rules[record->first_rule + at];
        if (rule->statement != REDDO2D_RULE_FIELD)
        {
            continue;
        }
        // the cast keeps the bits of a number below 0
        const embed_u64 number = (embed_u64)value[field];
        values.value[at] = (double)value[field];
        field += 1u;
        if (!sprite_field_held(&write->form, &values, rule))
        {
            continue;
        }
        int sign = 0;
        // the zeros of a field are 84 at most
        const unsigned int zeros = (unsigned int)rule->more;
        switch (rule->kind)
        {
        case REDDO2D_FIELD_ZERO:
            pixel_zeros_put(out, zeros);
            break;
        case REDDO2D_FIELD_NAME16: {
            const unsigned long long length = pixel_length(name);
            pixel_number_put(out, length, 2u);
            (void)mmgr_line_put_n(&out->line, name, length);
            break;
        }
        case REDDO2D_FIELD_RGBA32:
            pixel_number_put(out, color_bytes((Color)number), 4u);
            break;
        case REDDO2D_FIELD_RGB24:
            pixel_number_put(out, color_bytes((Color)number), 3u);
            break;
        case REDDO2D_FIELD_COUNT32:
        case REDDO2D_FIELD_LAST32:
            pixel_number_put(out, number, 4u);
            break;
        case REDDO2D_FIELD_MANY16:
            pixel_number_put(out, number, 2u);
            pixel_zeros_put(out, zeros);
            break;
        default: {
            const unsigned int bytes = sprite_number_bytes(rule->kind, &sign);
            if (bytes != 0u)
            {
                pixel_number_put(out, number, bytes);
            }
            break;
        }
        }
    }
}

// the record that the last field of `record` holds many of
static const Reddo2dRuleRecord *record_inside(const AseWrite *write, const Reddo2dRuleRecord *record)
{
    const Reddo2dRuleRecord *inside = EMBED_NULL;
    for (unsigned int at = 0u; at < record->rules; at += 1u)
    {
        const char *const name = write->rules.rules[record->first_rule + at].other;
        // a word of a ruleset is below REDDO2D_RULE_BYTES
        const StatementWord word = {name, (unsigned int)pixel_length(name)};
        inside = (word.length != 0u) ? sprite_record_named(&write->rules, word) : inside;
    }
    return inside;
}

// A chunk of the type `type` begun, with its fields. The answer is its record
static const Reddo2dRuleRecord *chunk_begun(AseWrite *write, unsigned int type, const embed_i64 *value,
                                            const char *name)
{
    static const char s_no_type[1] = {0};
    char code[REDDO2D_RULE_BYTES];
    VerbaLinea line = mmgr_line_over(code, EMBED_SIZEOF(code));
    mmgr_line_hex(&line, type, 4u);
    (void)mmgr_line_finish(&line);
    const Reddo2dRuleRecord *const record = sprite_record_at(&write->rules, code, s_no_type);
    write->chunk = reddo2d_shadow_size(write->out);
    write->chunks += 1u;
    pixel_number_put(write->out, 0u, 4u);
    pixel_number_put(write->out, type, 2u);
    record_put(write, record, value, name, 0u);
    return record;
}

static void chunk_ended(const AseWrite *write)
{
    (void)pixel_number_set(write->out, write->chunk, reddo2d_shadow_size(write->out) - write->chunk, 4u);
}

// the user data of the chunk before it, or nothing where the note is empty and `always` is 0
static void note_put(AseWrite *write, const PixelNote *note, int always)
{
    const unsigned int flags =
        ((note->text[0] != '\0') ? ASE_NOTE_TEXT : 0u) | ((note->color != 0u) ? ASE_NOTE_COLOR : 0u);
    if ((flags != 0u) || always)
    {
        (void)chunk_begun(write, ASE_CHUNK_USER_DATA, (const embed_i64[]){flags, 0, note->color, 0}, note->text);
        chunk_ended(write);
    }
}

// The words of `image` put as a zlib stream of pixels in the mode `mode`, or of tiles
static void image_put(AseWrite *write, const PixelImage *image, unsigned int mode, int tiles)
{
    const unsigned int each = (tiles || (mode == PIXEL_RGB)) ? 4u : ((mode == PIXEL_GRAY) ? 2u : 1u);
    const embed_word count = (embed_word)image->width * image->height;
    const unsigned long long size = (unsigned long long)count * each;
    const unsigned long long room = deflate_raw_bound(size) + 64ULL;
    unsigned char *const raw = (unsigned char *)pixel_work(size);
    unsigned char *const to = (unsigned char *)pixel_work(room);
    embed_u32 *const row = (embed_u32 *)pixel_work((unsigned long long)image->width * EMBED_SIZEOF(embed_u32));
    long long made = ENGINE_BYTES_ERROR;
    if ((raw != EMBED_NULL) && (to != EMBED_NULL) && (row != EMBED_NULL))
    {
        for (unsigned int y = 0u; y < image->height; y += 1u)
        {
            pixel_image_row_read(image, 0u, y, image->width, row);
            unsigned char *const line = raw + ((unsigned long long)y * image->width * each);
            if (tiles)
            {
                pixel_words_narrowed(line, row, image->width);
            }
            else if (mode == PIXEL_RGB)
            {
                pixel_colors_narrowed(line, row, image->width);
            }
            else if (mode == PIXEL_GRAY)
            {
                pixel_grays_narrowed(line, row, image->width);
            }
            else
            {
                pixel_lanes_narrowed(line, row, image->width);
            }
        }
        made = deflate_zlib_encode(&(DeflateZlibRequest){.in = raw,
                                                         .in_bytes = size,
                                                         .out = to,
                                                         .out_capacity = room,
                                                         .recipe = {6u, 8u, 15u, DEFLATE_ZLIB_DEFAULT}});
    }
    write->failed = write->failed || (made < 0LL);
    // a count that is not an error is not negative
    (void)mmgr_line_put_n(&write->out->line, (const char *)to, (made < 0LL) ? 0u : (embed_word)made);
    pixel_cell_free(row);
    pixel_cell_free(raw);
    pixel_cell_free(to);
}

static void head_chunks_put(AseWrite *write, const PixelSprite *sprite)
{
    Reddo2dShadow *const out = write->out;
    (void)chunk_begun(write, ASE_CHUNK_PROFILE, (const embed_i64[]){ASE_PROFILE_SRGB, 0, 0, 0, 0}, EMBED_NULL);
    chunk_ended(write);
    // a reader refuses a palette of no colors, and thus such a sprite has none
    if (sprite->colors != 0u)
    {
        const Reddo2dRuleRecord *const palette = chunk_begun(
            write, ASE_CHUNK_PALETTE, (const embed_i64[]){sprite->colors, 0, sprite->colors - 1u, 0, 0}, EMBED_NULL);
        const Reddo2dRuleRecord *const color = record_inside(write, palette);
        for (unsigned int at = 0u; at < sprite->colors; at += 1u)
        {
            record_put(write, color, (const embed_i64[]){0, sprite->palette[at], 0}, EMBED_NULL, 0u);
        }
        chunk_ended(write);
    }
    note_put(write, &sprite->note, 0);
    for (unsigned int at = 0u; at < sprite->tilesets; at += 1u)
    {
        const PixelTileset tileset = pixel_tileset(sprite, at);
        (void)chunk_begun(write, ASE_CHUNK_TILESET,
                          (const embed_i64[]){at, ASE_TILESET_INSIDE | ASE_TILESET_ZERO, tileset.count, tileset.width,
                                              tileset.height, tileset.base, 0, 0, 0, 0, 0},
                          tileset.name);
        const unsigned long long size_at = reddo2d_shadow_size(out);
        pixel_number_put(out, 0u, 4u);
        image_put(write, tileset.image, sprite->mode, 0);
        (void)pixel_number_set(out, size_at, reddo2d_shadow_size(out) - size_at - 4ULL, 4u);
        chunk_ended(write);
    }
}

static void layers_put(AseWrite *write, const PixelSprite *sprite)
{
    for (unsigned int at = 0u; at < sprite->layers; at += 1u)
    {
        const PixelLayer layer = pixel_layer(sprite, at);
        (void)chunk_begun(write, ASE_CHUNK_LAYER,
                          (const embed_i64[]){layer.flags, layer.type, layer.level, 0, 0, layer.blend, layer.opacity, 0,
                                              0, layer.tileset, 0},
                          layer.name);
        chunk_ended(write);
        note_put(write, &layer.note, 0);
    }
}

static void tags_put(AseWrite *write, const PixelSprite *sprite)
{
    if (sprite->tags == 0u)
    {
        return;
    }
    const Reddo2dRuleRecord *const tags =
        chunk_begun(write, ASE_CHUNK_TAGS, (const embed_i64[]){sprite->tags}, EMBED_NULL);
    const Reddo2dRuleRecord *const inside = record_inside(write, tags);
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        const PixelTag tag = pixel_tag(sprite, at);
        record_put(write, inside,
                   (const embed_i64[]){tag.from, tag.to, tag.direction, tag.repeat, 0, tag.note.color, 0, 0}, tag.name,
                   0u);
    }
    chunk_ended(write);
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        // each tag has a user data, as a reader counts them
        const PixelTag tag = pixel_tag(sprite, at);
        note_put(write, &tag.note, 1);
    }
}

static void slices_put(AseWrite *write, const PixelSprite *sprite)
{
    unsigned int keys = 0u;
    for (unsigned int at = 0u; at < sprite->slices; at += keys)
    {
        const PixelSlice slice = pixel_slice(sprite, at);
        keys = 1u;
        while (((at + keys) < sprite->slices) && (pixel_slice(sprite, at + keys).group == slice.group))
        {
            keys += 1u;
        }
        const Reddo2dRuleRecord *const record =
            chunk_begun(write, ASE_CHUNK_SLICE, (const embed_i64[]){keys, slice.flags, 0, 0, 0}, slice.name);
        const Reddo2dRuleRecord *const inside = record_inside(write, record);
        for (unsigned int key = 0u; key < keys; key += 1u)
        {
            const PixelSlice put = pixel_slice(sprite, at + key);
            record_put(write, inside,
                       (const embed_i64[]){put.frame, put.box.x, put.box.y, put.box.width, put.box.height, put.center.x,
                                           put.center.y, put.center.width, put.center.height, put.pivot_x, put.pivot_y},
                       EMBED_NULL, slice.flags);
        }
        chunk_ended(write);
        note_put(write, &slice.note, 0);
    }
}

// the first frame before `frame` whose cel of `layer` has a link to this one, PIXEL_NONE for none
static unsigned int linked_frame(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    const PixelCel cel = pixel_cel(sprite, layer, frame);
    for (unsigned int at = 0u; (cel.link != 0u) && (at < frame); at += 1u)
    {
        const PixelCel other = pixel_cel(sprite, layer, at);
        if ((other.link == cel.link) && (other.image == cel.image))
        {
            return at;
        }
    }
    return PIXEL_NONE;
}

static void cels_put(AseWrite *write, const PixelSprite *sprite, unsigned int frame)
{
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        const PixelCel cel = pixel_cel(sprite, layer, frame);
        if (cel.image == EMBED_NULL)
        {
            continue;
        }
        const unsigned int linked = linked_frame(sprite, layer, frame);
        const int tiles = pixel_layer(sprite, layer).type == PIXEL_LAYER_TILEMAP;
        const unsigned int type = (linked != PIXEL_NONE) ? ASE_CEL_LINKED : (tiles ? ASE_CEL_TILEMAP : ASE_CEL_ZLIB);
        const Reddo2dRuleRecord *const record = chunk_begun(
            write, ASE_CHUNK_CEL, (const embed_i64[]){layer, cel.x, cel.y, cel.opacity, type, cel.z, 0, 0}, EMBED_NULL);
        const Reddo2dRuleRecord *const typed = sprite_record_typed(&write->rules, record->name, type);
        if (type == ASE_CEL_LINKED)
        {
            record_put(write, typed, (const embed_i64[]){linked}, EMBED_NULL, 0u);
        }
        else
        {
            // the masks are for a tilemap, and an image has its size alone
            record_put(write, typed,
                       (const embed_i64[]){cel.image->width, cel.image->height, 32, PIXEL_TILE_ID, PIXEL_TILE_X,
                                           PIXEL_TILE_Y, PIXEL_TILE_D, 0, 0},
                       EMBED_NULL, 0u);
            image_put(write, cel.image, sprite->mode, tiles);
        }
        chunk_ended(write);
        note_put(write, &cel.note, 0);
    }
}

static void frame_put(AseWrite *write, const PixelSprite *sprite, unsigned int frame)
{
    Reddo2dShadow *const out = write->out;
    const unsigned long long start = reddo2d_shadow_size(out);
    write->chunks = 0u;
    pixel_number_put(out, 0u, 4u);
    pixel_number_put(out, SPRITE_FRAME_MARK, 2u);
    pixel_number_put(out, 0u, 2u);
    record_put(write, &write->rules.records[ASE_RECORD_FRAME], (const embed_i64[]){pixel_duration(sprite, frame), 0},
               EMBED_NULL, 0u);
    pixel_number_put(out, 0u, 4u);
    if (frame == 0u)
    {
        head_chunks_put(write, sprite);
        layers_put(write, sprite);
        tags_put(write, sprite);
        slices_put(write, sprite);
    }
    cels_put(write, sprite, frame);
    (void)pixel_number_set(out, start, reddo2d_shadow_size(out) - start, 4u);
    (void)pixel_number_set(out, start + 6ULL, (write->chunks < SPRITE_CHUNKS_OLD) ? write->chunks : SPRITE_CHUNKS_OLD,
                           2u);
    (void)pixel_number_set(out, start + SPRITE_FRAME_HEAD - 4ULL, write->chunks, 4u);
}

int pixel_ase_written(const PixelSprite *sprite, Reddo2dShadow *out)
{
    AseWrite write = {.out = out};
    if (sprite_text_rules(&write.rules, &write.cell, PIXEL_OWNER) != REDDO2D_READ)
    {
        return 0;
    }
    write.form = (SpriteForm){.rules = &write.rules, .owner = PIXEL_OWNER, .flags = ASE_FILE_OPACITY | ASE_FILE_GROUPS};
    const unsigned int depth = (sprite->mode == PIXEL_RGB) ? 32u : ((sprite->mode == PIXEL_GRAY) ? 16u : 8u);
    pixel_number_put(out, 0u, 4u);
    pixel_number_put(out, SPRITE_FILE_MARK, 2u);
    pixel_number_put(out, sprite->frames, 2u);
    record_put(&write, &write.rules.records[ASE_RECORD_SPRITE],
               (const embed_i64[]){sprite->width, sprite->height, depth, write.form.flags, pixel_duration(sprite, 0), 0,
                                   sprite->clear, 0, sprite->colors, sprite->ratio_x, sprite->ratio_y, sprite->grid.x,
                                   sprite->grid.y, sprite->grid.width, sprite->grid.height, 0},
               EMBED_NULL, 0u);
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        frame_put(&write, sprite, frame);
    }
    g_platform_guard->buf_release(write.cell, PIXEL_OWNER);
    return !write.failed && mmgr_line_ok(&out->line) && pixel_number_set(out, 0ULL, reddo2d_shadow_size(out), 4u);
}

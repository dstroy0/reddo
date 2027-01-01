// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sprite_text_import.c: a file of Aseprite as a sprite text. Each chunk goes into a statement by the fields of its
// record. The export then makes the bytes of that statement, and they must be those of the chunk. Else the chunk goes
// into the text as its bytes, with a note. Thus a chunk that the ruleset does not have comes back whole. So does an
// image that another encoder packed
#include "codecs/inflate/inflate.h"
#include "sprite_text_internal.h"
#include "text/messages/messages.h"

// A part of the file: its bytes with their count, and the place of the next one. `failed` is 1 after a read past the
// end
typedef struct
{
    const unsigned char *bytes;
    unsigned int length;
    unsigned int at;
    int failed;
} SpriteView;

// The next `count` bytes of `view`, the lowest first, 8 at most. A read past the end gives 0
static embed_u64 import_number(SpriteView *view, unsigned int count)
{
    view->failed = view->failed || (count > (view->length - view->at));
    embed_u64 value = 0u;
    for (unsigned int at = 0u; !view->failed && (at < count); at += 1u)
    {
        value |= (embed_u64)view->bytes[view->at + at] << (8u * at);
    }
    view->at += view->failed ? 0u : count;
    return value;
}

// the next `count` bytes of `view`, EMBED_NULL past its end
static const unsigned char *import_bytes(SpriteView *view, embed_u64 count)
{
    view->failed = view->failed || (count > (view->length - view->at));
    const unsigned char *const bytes = &view->bytes[view->at];
    // the comparison comes first, and thus the cast holds the count
    view->at += view->failed ? 0u : (unsigned int)count;
    return view->failed ? EMBED_NULL : bytes;
}

// a new line of the text at the depth `depth`
static void import_line_begun(VerbaLinea *out, unsigned int depth)
{
    static const char s_blank[] = "                                                                ";
    const unsigned int most = (unsigned int)(EMBED_SIZEOF(s_blank) - 1u);
    (void)mmgr_line_put_n(out, s_blank, ((2u * depth) < most) ? (2u * depth) : most);
}

// the whole number `value` of `bytes` bytes, below 0 where its top bit is 1 and `sign` is 1
static void import_whole_put(VerbaLinea *out, embed_u64 value, unsigned int bytes, int sign)
{
    const int below = sign && (((value >> ((8u * bytes) - 1u)) & 1u) != 0u);
    const embed_u64 top = (bytes == 8u) ? ~0ULL : ((1ULL << (8u * bytes)) - 1ULL);
    mmgr_line_put(out, below ? "-" : "");
    mmgr_line_decimal(out, below ? ((0ULL - value) & top) : value, 1u);
}

// The bytes `bytes` as hex digits, a word for each `group` bytes of them
static void import_hex_put(VerbaLinea *out, const unsigned char *bytes, embed_word count, unsigned int group)
{
    for (embed_word at = 0u; at < count; at += 1u)
    {
        mmgr_line_put(out, ((at % group) == 0u) ? " " : "");
        mmgr_line_hex(out, bytes[at], 2u);
    }
}

// The next text of `view` with its count of 2 bytes, in quotes. Each byte that a quoted word does not hold is an entity
static void import_name_put(VerbaLinea *out, SpriteView *view)
{
    const unsigned int length = (unsigned int)import_number(view, 2u);
    // a char and an unsigned char have the same bytes
    const char *const text = (const char *)import_bytes(view, length);
    unsigned int at = 0u;
    mmgr_line_put(out, " \"");
    while ((text != EMBED_NULL) && (at < length))
    {
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at,
                                                            .cap = length - at, .other = "\"&\r\n");
        (void)mmgr_line_put_n(out, text + at, plain);
        at += plain;
        if (at < length)
        {
            mmgr_line_put(out, (text[at] == '"')    ? "&quot;"
                               : (text[at] == '&')  ? "&amp;"
                               : (text[at] == '\n') ? "&#10;"
                                                    : "&#13;");
            at += 1u;
        }
    }
    mmgr_line_ch(out, '"');
}

// The `bytes` bytes of an image as rows of `row` bytes, a word for each `group` bytes. With `whole`, a word is a whole
// number of 4 bytes
static void import_rows_put(VerbaLinea *out, const unsigned char *image, embed_word bytes, embed_word row,
                            unsigned int group, int whole, unsigned int depth)
{
    for (embed_word at = 0u; at < bytes; at += row)
    {
        const embed_word count = ((bytes - at) < row) ? (bytes - at) : row;
        import_line_begun(out, depth);
        mmgr_line_put(out, SPRITE_ROW);
        if (!whole)
        {
            import_hex_put(out, image + at, count, group);
        }
        for (embed_word tile = 0u; whole && (tile < count); tile += 4u)
        {
            SpriteView view = {image + at + tile, 4u, 0u, 0};
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, import_number(&view, 4u), 1u);
        }
        mmgr_line_ch(out, '\n');
    }
}

// The image of `rows` rows of `row` bytes from the next `length` bytes of `view`, which zlib packed where `packed`
// is 1. The body goes onto `out`, and an image with no byte has none. The answer is 1, or 0 for data that does not read
static int import_image_put(const SpriteForm *form, SpriteView *view, embed_u64 length, double row, double rows,
                            int packed, int whole, unsigned int depth, VerbaLinea *out)
{
    const unsigned char *const data = import_bytes(view, length);
    const double size = row * rows;
    if ((data == EMBED_NULL) || (size >= (double)REDDO2D_FILE_BYTES))
    {
        return 0;
    }
    // the comparison comes first, and thus the cast holds the size
    const embed_word bytes = (embed_word)size;
    unsigned char *const cell =
        packed ? (unsigned char *)g_platform_guard->temporary_buf_alloc(bytes + 1u, form->owner) : EMBED_NULL;
    int read = packed ? (cell != EMBED_NULL) : (length == bytes);
    if (packed && read)
    {
        const long long made = inflate_zlib_decode(
            &(EngineBytesRequest){.in = data, .in_bytes = length, .out = cell, .out_capacity = bytes + 1u});
        read = made == (long long)bytes;
    }
    if (read && (bytes != 0u))
    {
        mmgr_line_put(out, " " SPRITE_BODY "\n");
        import_rows_put(out, packed ? cell : data, bytes, (embed_word)row, form->pixel, whole, depth + 1u);
        import_line_begun(out, depth);
        mmgr_line_put(out, SPRITE_END);
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, form->owner);
    }
    return read;
}

static void import_property_put(VerbaLinea *out, SpriteView *view, unsigned int depth, unsigned int inside);

// The value of the type `type`, which is next in `view`, as the words of a statement at the depth `depth`. A vector and
// a map have a body
static void import_value_put(VerbaLinea *out, SpriteView *view, unsigned int type, unsigned int depth,
                             unsigned int inside)
{
    const int known = (type != SPRITE_TYPE_MIXED) && (type < SPRITE_TYPES) && (inside < SPRITE_DEPTH);
    view->failed = view->failed || !known;
    if (view->failed)
    {
        return;
    }
    switch (type)
    {
    case SPRITE_TYPE_BOOL:
        mmgr_line_put(out, (import_number(view, 1u) != 0u) ? " true" : " false");
        return;
    case SPRITE_TYPE_FIXED: {
        // the cast keeps the 32 bits of the number with its sign
        const embed_i32 fixed = (embed_i32)(embed_u32)import_number(view, 4u);
        mmgr_line_ch(out, ' ');
        mmgr_line_general(out, (double)fixed / 65536.0, 17u, 0u, EMBED_FALSE);
        return;
    }
    case SPRITE_TYPE_FLOAT: {
        // 4 bytes fit an embed_u32
        const embed_u32 bits = (embed_u32)import_number(view, 4u);
        float number = 0.0f;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &number, .src = &bits, .bytes = EMBED_SIZEOF(number));
        mmgr_line_ch(out, ' ');
        mmgr_line_general(out, (double)number, 9u, 0u, EMBED_FALSE);
        return;
    }
    case SPRITE_TYPE_DOUBLE: {
        const embed_u64 bits = import_number(view, 8u);
        double number = 0.0;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &number, .src = &bits, .bytes = EMBED_SIZEOF(number));
        mmgr_line_ch(out, ' ');
        mmgr_line_general(out, number, 17u, 0u, EMBED_FALSE);
        return;
    }
    case SPRITE_TYPE_STRING:
        import_name_put(out, view);
        return;
    case SPRITE_TYPE_POINT:
    case SPRITE_TYPE_SIZE:
    case SPRITE_TYPE_RECT:
        for (unsigned int at = 0u; at < ((type == SPRITE_TYPE_RECT) ? 4u : 2u); at += 1u)
        {
            mmgr_line_ch(out, ' ');
            import_whole_put(out, import_number(view, 4u), 4u, 1);
        }
        return;
    case SPRITE_TYPE_UUID: {
        const unsigned char *const bytes = import_bytes(view, 16u);
        import_hex_put(out, bytes, (bytes != EMBED_NULL) ? 16u : 0u, 16u);
        return;
    }
    case SPRITE_TYPE_VECTOR:
    case SPRITE_TYPE_MAP:
        break;
    default:
        mmgr_line_ch(out, ' ');
        // the odd types have no sign, and the first of the numbers is 2
        import_whole_put(out, import_number(view, sprite_type_bytes[type]), sprite_type_bytes[type], (type % 2u) == 0u);
        return;
    }
    const embed_u64 count = import_number(view, 4u);
    const int vector = type == SPRITE_TYPE_VECTOR;
    const unsigned int each = vector ? (unsigned int)import_number(view, 2u) : SPRITE_TYPE_MIXED;
    view->failed = view->failed || (each >= SPRITE_TYPES);
    mmgr_line_put(out, vector ? " " : "");
    mmgr_line_put(out, (vector && !view->failed) ? sprite_type_words[each] : "");
    mmgr_line_put(out, (count != 0u) ? " " SPRITE_BODY "\n" : "");
    for (embed_u64 at = 0u; !view->failed && (at < count); at += 1u)
    {
        if (!vector)
        {
            import_property_put(out, view, depth + 1u, inside + 1u);
            continue;
        }
        const unsigned int own = (each == SPRITE_TYPE_MIXED) ? (unsigned int)import_number(view, 2u) : each;
        view->failed = view->failed || (own >= SPRITE_TYPES);
        import_line_begun(out, depth + 1u);
        mmgr_line_put(out, SPRITE_ITEM);
        mmgr_line_put(out, (each == SPRITE_TYPE_MIXED) ? " " : "");
        mmgr_line_put(out, ((each == SPRITE_TYPE_MIXED) && !view->failed) ? sprite_type_words[own] : "");
        import_value_put(out, view, own, depth + 1u, inside + 1u);
        mmgr_line_ch(out, '\n');
    }
    if (count != 0u)
    {
        import_line_begun(out, depth);
        mmgr_line_put(out, SPRITE_END);
    }
}

// the next property of `view` as a statement at the depth `depth`
static void import_property_put(VerbaLinea *out, SpriteView *view, unsigned int depth, unsigned int inside)
{
    import_line_begun(out, depth);
    mmgr_line_put(out, SPRITE_PROPERTY);
    import_name_put(out, view);
    const unsigned int type = (unsigned int)import_number(view, 2u);
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, (!view->failed && (type < SPRITE_TYPES)) ? sprite_type_words[type] : "");
    import_value_put(out, view, type, depth, inside);
    mmgr_line_ch(out, '\n');
}

// the maps of properties that are next in `view` as the body of a statement at the depth `depth`
static void import_maps_put(VerbaLinea *out, SpriteView *view, unsigned int depth)
{
    // the export works the size of the maps out again
    (void)import_number(view, 4u);
    const embed_u64 maps = import_number(view, 4u);
    mmgr_line_put(out, " " SPRITE_BODY "\n");
    for (embed_u64 map = 0u; !view->failed && (map < maps); map += 1u)
    {
        import_line_begun(out, depth + 1u);
        mmgr_line_put(out, SPRITE_PROPERTIES " ");
        mmgr_line_decimal(out, import_number(view, 4u), 1u);
        const embed_u64 count = import_number(view, 4u);
        mmgr_line_put(out, (count != 0u) ? " " SPRITE_BODY "\n" : "\n");
        for (embed_u64 at = 0u; !view->failed && (at < count); at += 1u)
        {
            import_property_put(out, view, depth + 2u, 0u);
        }
        if (count != 0u)
        {
            import_line_begun(out, depth + 1u);
            mmgr_line_put(out, SPRITE_END "\n");
        }
    }
    import_line_begun(out, depth);
    mmgr_line_put(out, SPRITE_END);
}

// The number of the field at the place `at` of the record of `values`, which is next in `view`. A value that the text
// can leave out is not there. A bit with a key of its own is a truth
static void import_number_put(const SpriteForm *form, SpriteView *view, SpriteValues *values, unsigned int at,
                              VerbaLinea *out)
{
    const Reddo2dRule *const rules = &form->rules->rules[values->record->first_rule];
    const Reddo2dRule *const rule = &rules[at];
    int sign = 0;
    const unsigned int bytes = sprite_number_bytes(rule->kind, &sign);
    const embed_u64 bits = import_number(view, bytes);
    const embed_u64 top = 1ULL << (8u * bytes);
    const int below = sign && ((bits & (top >> 1u)) != 0u);
    // a field has 4 bytes at most, which a double holds exactly
    const double whole = below ? ((double)bits - (double)top) : (double)bits;
    const double value = (rule->kind == REDDO2D_FIELD_FIXED32) ? (whole / 65536.0) : whole;
    values->value[at] = value;
    embed_u64 rest = bits;
    const char *word = EMBED_NULL;
    int flagged = 0;
    for (unsigned int row = at + 1u; (row < values->record->rules) && (rules[row].statement != REDDO2D_RULE_FIELD);
         row += 1u)
    {
        const int flag = rules[row].statement == REDDO2D_RULE_FLAG;
        const int held = flag && ((bits & rules[row].bits) != 0u);
        word = (!flag && ((double)rules[row].bits == value)) ? rules[row].member : word;
        rest &= held ? ~(embed_u64)rules[row].bits : ~0ULL;
        flagged = flagged || flag;
        if (held && (rules[row].kind != REDDO2D_TEST_GIVEN))
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_put(out, rules[row].member);
            mmgr_line_put(out, " true");
        }
    }
    const double shown = flagged ? (double)rest : value;
    if ((shown == rule->fallback) && (rule->bits == 0u))
    {
        return;
    }
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, rule->member);
    mmgr_line_ch(out, ' ');
    if (word != EMBED_NULL)
    {
        mmgr_line_put(out, word);
        return;
    }
    // a whole number of 4 bytes has 10 digits, and 17 give each step of 16.16 back
    mmgr_line_general(out, shown, 17u, 0u, EMBED_FALSE);
}

static void import_fields_put(const SpriteForm *form, SpriteView *view, SpriteValues *values, unsigned int depth,
                              VerbaLinea *out);

// The next `count` records `name` of `view` as the body of a statement at the depth `depth`
static void import_records_put(const SpriteForm *form, SpriteView *view, const char *name, double count,
                               unsigned int above, unsigned int depth, VerbaLinea *out)
{
    // the name of a record is a text of the ruleset with a 0 at its end
    const StatementWord word = {
        name, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_RULE_BYTES)};
    const Reddo2dRuleRecord *const record = sprite_record_named(form->rules, word);
    // each record has a byte at least
    view->failed = view->failed || (record == EMBED_NULL) || (count > (double)view->length);
    if (view->failed || (count <= 0.0))
    {
        return;
    }
    mmgr_line_put(out, " " SPRITE_BODY "\n");
    // the count is at most the bytes of the view, which an unsigned int holds
    for (unsigned int at = 0u; !view->failed && ((double)at < count); at += 1u)
    {
        SpriteValues values = {.record = record, .above = above};
        import_line_begun(out, depth + 1u);
        mmgr_line_put(out, name);
        import_fields_put(form, view, &values, depth + 1u, out);
        mmgr_line_ch(out, '\n');
    }
    import_line_begun(out, depth);
    mmgr_line_put(out, SPRITE_END);
}

// the next `count` bytes of `view` as the rows of a body, `row` bytes in each, a word for each `group` of them
static void import_blob_put(SpriteView *view, embed_u64 count, unsigned int row, unsigned int group, unsigned int depth,
                            VerbaLinea *out)
{
    const unsigned char *const bytes = import_bytes(view, count);
    if ((bytes == EMBED_NULL) || (count == 0u))
    {
        return;
    }
    mmgr_line_put(out, " " SPRITE_BODY "\n");
    import_rows_put(out, bytes, (embed_word)count, row, group, 0, depth + 1u);
    import_line_begun(out, depth);
    mmgr_line_put(out, SPRITE_END);
}

// the field at the place `at` of the record of `values`, which is no number
static void import_field_put(const SpriteForm *form, SpriteView *view, SpriteValues *values, unsigned int at,
                             unsigned int depth, VerbaLinea *out)
{
    const Reddo2dRule *const rule = &form->rules->rules[values->record->first_rule + at];
    const double width = sprite_value(form, values, "width");
    const double height = sprite_value(form, values, "height");
    // the flags of a chunk have 4 bytes at most
    const unsigned int above = (unsigned int)sprite_value(form, values, "flags");
    const embed_u64 rest = view->length - view->at;
    switch (rule->kind)
    {
    case REDDO2D_FIELD_NAME16:
        mmgr_line_ch(out, ' ');
        mmgr_line_put(out, rule->member);
        import_name_put(out, view);
        return;
    case REDDO2D_FIELD_ZERO:
    case REDDO2D_FIELD_RGBA32:
    case REDDO2D_FIELD_RGB24:
    case REDDO2D_FIELD_UUID: {
        // the zeros of a field are far below an unsigned int
        const unsigned int count = (rule->kind == REDDO2D_FIELD_ZERO)     ? (unsigned int)rule->more
                                   : (rule->kind == REDDO2D_FIELD_RGBA32) ? 4u
                                   : (rule->kind == REDDO2D_FIELD_RGB24)  ? 3u
                                                                          : 16u;
        const unsigned char *const bytes = import_bytes(view, count);
        const int empty = (bytes == EMBED_NULL) ||
                          (EMBED_CALL(memor.run, MemoriaCfg, .src = bytes, .bytes = count, .val = 0) == count);
        // a color of its own stands also where each byte of it is 0
        if (!empty || ((rule->kind == REDDO2D_FIELD_RGBA32) && (bytes != EMBED_NULL)))
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_put(out, rule->member);
            import_hex_put(out, bytes, count, count);
        }
        return;
    }
    case REDDO2D_FIELD_MANY16:
    case REDDO2D_FIELD_MANY32: {
        const double count = (double)import_number(view, (rule->kind == REDDO2D_FIELD_MANY16) ? 2u : 4u);
        (void)import_bytes(view, (embed_u64)rule->more);
        import_records_put(form, view, rule->other, count, above, depth, out);
        return;
    }
    case REDDO2D_FIELD_COUNT32:
    case REDDO2D_FIELD_LAST32:
        // the records of the body give both again
        values->value[at] = (double)import_number(view, 4u);
        return;
    case REDDO2D_FIELD_LISTED:
        import_records_put(form, view, rule->other, sprite_value(form, values, rule->from), above, depth, out);
        return;
    case REDDO2D_FIELD_RANGED:
        import_records_put(form, view, rule->other,
                           (sprite_value(form, values, "last") - sprite_value(form, values, "first")) + 1.0, above,
                           depth, out);
        return;
    case REDDO2D_FIELD_PACKED8: {
        const unsigned int count = (unsigned int)import_number(view, 1u);
        import_blob_put(view, 3u * (embed_u64)((count == 0u) ? 256u : count), 3u * SPRITE_COLOR_ROW, 3u, depth, out);
        return;
    }
    case REDDO2D_FIELD_BLOB32:
        import_blob_put(view, import_number(view, 4u), SPRITE_BLOB_ROW, SPRITE_BLOB_ROW, depth, out);
        return;
    case REDDO2D_FIELD_RAW:
    case REDDO2D_FIELD_PIXELS:
        view->failed = !import_image_put(form, view, rest, width * form->pixel, height,
                                         rule->kind == REDDO2D_FIELD_PIXELS, 0, depth, out);
        return;
    case REDDO2D_FIELD_TILES:
        view->failed = !import_image_put(form, view, rest, width * 4.0, height, 1, 1, depth, out);
        return;
    case REDDO2D_FIELD_TILESET: {
        const embed_u64 length = import_number(view, 4u);
        view->failed = !import_image_put(form, view, length, sprite_value(form, values, "tileWidth") * form->pixel,
                                         sprite_value(form, values, "tileHeight") * sprite_value(form, values, "count"),
                                         1, 0, depth, out);
        return;
    }
    case REDDO2D_FIELD_PROPERTIES:
        import_maps_put(out, view, depth);
        return;
    default:
        view->failed = 1;
        return;
    }
}

// the fields of the record of `values`, which are next in `view`, as the keys and the body of a statement
static void import_fields_put(const SpriteForm *form, SpriteView *view, SpriteValues *values, unsigned int depth,
                              VerbaLinea *out)
{
    view->failed = view->failed || (values->record->rules > SPRITE_FIELDS);
    for (unsigned int at = 0u; !view->failed && (at < values->record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &form->rules->rules[values->record->first_rule + at];
        int sign = 0;
        if ((rule->statement != REDDO2D_RULE_FIELD) || !sprite_field_held(form, values, rule))
        {
            continue;
        }
        if (rule->kind == REDDO2D_FIELD_TYPED)
        {
            SpriteValues typed = {
                .record = sprite_record_typed(form->rules, values->record->name, sprite_value(form, values, "type"))};
            view->failed = typed.record == EMBED_NULL;
            if (!view->failed)
            {
                import_fields_put(form, view, &typed, depth, out);
            }
            return;
        }
        if (sprite_number_bytes(rule->kind, &sign) != 0u)
        {
            import_number_put(form, view, values, at, out);
        }
        else
        {
            import_field_put(form, view, values, at, depth, out);
        }
    }
}

// The chunk of the type `type` in `view` as a statement onto `text`. 1 where the export of that statement gives each
// byte of the chunk `whole`, or 0
static int import_chunk_tried(const SpriteForm *form, unsigned int type, SpriteView *view, const SpriteView *whole,
                              PlatformText *text)
{
    char code[8];
    VerbaLinea line = mmgr_line_over(code, EMBED_SIZEOF(code));
    mmgr_line_hex(&line, type, 4u);
    (void)mmgr_line_finish(&line);
    const Reddo2dRuleRecord *const record = sprite_record_at(form->rules, code, "");
    if (record == EMBED_NULL)
    {
        return 0;
    }
    SpriteValues values = {.record = record};
    import_line_begun(&text->line, 2u);
    mmgr_line_put(&text->line, record->name);
    import_fields_put(form, view, &values, 2u, &text->line);
    mmgr_line_ch(&text->line, '\n');
    const char *const bytes = (!view->failed && mmgr_line_ok(&text->line)) ? platform_text_bytes(text) : EMBED_NULL;
    if (bytes == EMBED_NULL)
    {
        return 0;
    }
    PlatformText again;
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(form->owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    SpriteCursor cursor = {.text = bytes, .length = (unsigned int)platform_text_size(text)};
    const int made = sprite_chunk_exported(form, &cursor, &again) == REDDO2D_READ;
    const char *const back = made ? platform_text_bytes(&again) : EMBED_NULL;
    const int same =
        (back != EMBED_NULL) && (platform_text_size(&again) == whole->length) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = back, .other = whole->bytes, .bytes = whole->length) == 0);
    platform_text_ended(&again);
    return same;
}

// The chunk `whole` at the place `place` of the file onto `out`: as its statement, or as its bytes with a note
static void import_chunk_put(const SpriteForm *form, const Reddo2dSpriteTextCfg *args, const SpriteView *whole,
                             unsigned int place)
{
    SpriteView head = {whole->bytes, whole->length, 4u, 0};
    const unsigned int type = (unsigned int)import_number(&head, 2u);
    SpriteView inside = head;
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    VerbaLinea *const out = &args->text_out->line;
    const int kept = import_chunk_tried(form, type, &inside, whole, &text);
    const char *const bytes = kept ? platform_text_bytes(&text) : EMBED_NULL;
    if (bytes != EMBED_NULL)
    {
        // the text is below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(out, bytes, (embed_word)platform_text_size(&text));
    }
    else
    {
        import_line_begun(out, 2u);
        mmgr_line_put(out, SPRITE_CHUNK " ");
        mmgr_line_hex(out, type, 4u);
        import_blob_put(&head, whole->length - SPRITE_CHUNK_HEAD, SPRITE_BLOB_ROW, SPRITE_BLOB_ROW, 2u, out);
        mmgr_line_ch(out, '\n');
        if (args->notes_out != EMBED_NULL)
        {
            mmgr_line_decimal(&args->notes_out->line, place, 1u);
            char named[8];
            VerbaLinea number = mmgr_line_over(named, EMBED_SIZEOF(named));
            mmgr_line_hex(&number, type, 4u);
            (void)mmgr_line_finish(&number);
            mmgr_line_put(&args->notes_out->line, ": ");
            command_line_message_put(&(MessageCfg){.id = "reddo2d.note.chunk-bytes",
                                                   .out = &args->notes_out->line,
                                                   .names = (const char *const[]){"name"},
                                                   .values = (const char *const[]){named},
                                                   .count = 1u});
            mmgr_line_ch(&args->notes_out->line, '\n');
        }
    }
    platform_text_ended(&text);
}

// The frame that is next in `file` with its chunks onto the text of `args`. The answer is REDDO2D_READ, or a refusal
static unsigned int import_frame_put(const SpriteForm *form, const Reddo2dSpriteTextCfg *args, SpriteView *file)
{
    const unsigned int from = file->at;
    const embed_u64 size = import_number(file, 4u);
    const unsigned int mark = (unsigned int)import_number(file, 2u);
    const unsigned int old = (unsigned int)import_number(file, 2u);
    // the fields between the two counts are those of the record
    SpriteView fields = {&file->bytes[file->at], file->failed ? 0u : 4u, 0u, file->failed};
    (void)import_bytes(file, 4u);
    const unsigned int later = (unsigned int)import_number(file, 4u);
    if (file->failed || (size < SPRITE_FRAME_HEAD) || (size > (file->length - from)) || (mark != SPRITE_FRAME_MARK))
    {
        return file->failed ? REDDO2D_UNREAD : ((mark != SPRITE_FRAME_MARK) ? REDDO2D_MARKUP : REDDO2D_UNREAD);
    }
    VerbaLinea *const out = &args->text_out->line;
    SpriteValues values = {.record = sprite_record_at(form->rules, "frame", "")};
    if (values.record == EMBED_NULL)
    {
        return REDDO2D_UNKNOWN;
    }
    import_line_begun(out, 1u);
    mmgr_line_put(out, values.record->name);
    import_fields_put(form, &fields, &values, 1u, out);
    const unsigned int chunks = (later != 0u) ? later : old;
    mmgr_line_put(out, (chunks != 0u) ? " " SPRITE_BODY "\n" : "\n");
    // the size is inside the file, whose length is an unsigned int
    const unsigned int end = from + (unsigned int)size;
    for (unsigned int chunk = 0u; chunk < chunks; chunk += 1u)
    {
        SpriteView head = {file->bytes, end, file->at, 0};
        const embed_u64 length = import_number(&head, 4u);
        if (head.failed || (length < SPRITE_CHUNK_HEAD) || (length > (end - file->at)))
        {
            return REDDO2D_UNREAD;
        }
        const SpriteView whole = {&file->bytes[file->at], (unsigned int)length, 0u, 0};
        import_chunk_put(form, args, &whole, file->at);
        file->at += whole.length;
    }
    if (chunks != 0u)
    {
        import_line_begun(out, 1u);
        mmgr_line_put(out, SPRITE_END "\n");
    }
    file->at = end;
    return REDDO2D_READ;
}

// a note where the export of the text that `args` has does not give each byte of its file
static unsigned int import_trip_noted(const Reddo2dSpriteTextCfg *args, unsigned long long from)
{
    const char *const text = platform_text_bytes(args->text_out);
    if (text == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    PlatformText again;
    unsigned int line = 0u;
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int length = (unsigned int)(platform_text_size(args->text_out) - from);
    const unsigned int answer =
        EMBED_CALL(reddo2d_sprite_text_exported, Reddo2dSpriteTextCfg, .text = text + from, .length = length,
                   .text_out = &again, .owner = args->owner, .line_out = &line);
    const char *const bytes = platform_text_bytes(&again);
    const int same = (answer == REDDO2D_READ) && (bytes != EMBED_NULL) &&
                     (platform_text_size(&again) == args->length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes, .other = args->text, .bytes = args->length) == 0);
    platform_text_ended(&again);
    if (!same)
    {
        mmgr_line_put(&args->notes_out->line, "0: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    return REDDO2D_READ;
}

// The file of `args` as its text. The answer is REDDO2D_READ, or a refusal, with the place of the byte in `at`
static unsigned int import_file_put(SpriteForm *form, const Reddo2dSpriteTextCfg *args, unsigned int *at)
{
    // a char and an unsigned char have the same bytes
    SpriteView file = {(const unsigned char *)args->text, args->length, 0u, 0};
    (void)import_number(&file, 4u);
    const unsigned int mark = (unsigned int)import_number(&file, 2u);
    const unsigned int frames = (unsigned int)import_number(&file, 2u);
    SpriteValues values = {.record = sprite_record_at(form->rules, "header", "")};
    if (file.failed || (mark != SPRITE_FILE_MARK) || (args->length < SPRITE_FILE_HEAD) || (values.record == EMBED_NULL))
    {
        return REDDO2D_MARKUP;
    }
    VerbaLinea *const out = &args->text_out->line;
    mmgr_line_put(out, values.record->name);
    import_fields_put(form, &file, &values, 0u, out);
    // the depth and the flags of a header have 4 bytes at most
    const unsigned int depth = (unsigned int)sprite_value(form, &values, "depth");
    form->pixel = depth / 8u;
    form->flags = (unsigned int)sprite_value(form, &values, "flags");
    *at = file.at;
    if (file.failed || (file.at != SPRITE_FILE_HEAD) || ((depth != 8u) && (depth != 16u) && (depth != 32u)))
    {
        return REDDO2D_MARKUP;
    }
    mmgr_line_put(out, (frames != 0u) ? " " SPRITE_BODY "\n" : "\n");
    unsigned int answer = REDDO2D_READ;
    for (unsigned int frame = 0u; (answer == REDDO2D_READ) && (frame < frames); frame += 1u)
    {
        *at = file.at;
        answer = import_frame_put(form, args, &file);
    }
    mmgr_line_put(out, (frames != 0u) ? SPRITE_END "\n" : "");
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(out)) ? REDDO2D_TOO_LARGE : answer;
}

unsigned int reddo2d_sprite_text_imported(const Reddo2dSpriteTextCfg *args)
{
    const unsigned long long from = platform_text_size(args->text_out);
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int at = 0u;
    unsigned int answer = sprite_text_rules(&rules, &cell, args->owner);
    if (answer == REDDO2D_READ)
    {
        SpriteForm form = {.rules = &rules, .owner = args->owner};
        answer = import_file_put(&form, args, &at);
    }
    *args->line_out = (answer != REDDO2D_READ) ? at : 0u;
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    return ((answer == REDDO2D_READ) && (args->notes_out != EMBED_NULL)) ? import_trip_noted(args, from) : answer;
}

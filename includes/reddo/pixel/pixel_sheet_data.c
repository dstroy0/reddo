// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_sheet_data.c: the JSON of a sprite sheet, with the members and the lines that Aseprite gives it.
//
// The ruleset `texturepacker` has the members of each object. The write gives the values of an object in the order of
// that file. The writer of the texts of reddo then puts the tree out (json_text_internal.h). A build runs two times, to
// count the nodes and the bytes of the strings, and then to fill their cells
#include "pixel_sheet_internal.h"

#include "../reddo2d/json_text_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "text/json_tree/json_tree_calls.h"

// the lines of Aseprite among the variants of the ruleset
#define DATA_FORM_ASEPRITE 2u
// the bytes of the name of a frame
#define DATA_NAME 1024u
// the words of the table of sheets in the ruleset of the studio
#define DATA_FALSE 0u
#define DATA_APP 2u
#define DATA_VERSION 3u
#define DATA_FORMAT 4u
// the names of the frames of a sheet in their table: with no layer, and with one
#define DATA_NAME_FRAME 0u
#define DATA_NAME_LAYER 1u
// the marks of the kinds of values that a member has
#define DATA_NONE 0u
#define DATA_NUMBER 1u
#define DATA_TRUTH 2u
#define DATA_WORD 3u
#define DATA_TEXT 4u
#define DATA_COLOR 5u
#define DATA_OPEN 6u
#define DATA_ITEMS 7u

typedef struct SheetData SheetData;

// The value of a member. After an open object come the values of its members. The items of a list come from a call,
// which gives their count
typedef struct
{
    unsigned int kind;
    embed_i64 number;
    const char *text;
    unsigned int (*items)(SheetData *data, const Reddo2dRuleRecord *record);
} DataValue;

struct SheetData
{
    const PixelSprite *sprite;
    const PixelSheet *sheet;
    const SheetPart *part;
    unsigned int count;
    int width;
    int height;
    const Reddo2dRules *rules;
    JsonTree tree;
    // the strings and the numbers of the tree
    VerbaLinea *texts;
    // the bytes of the strings, EMBED_NULL while the build counts
    const char *bytes;
    // the layer or the slice whose items a list has
    unsigned int inside;
};

#define NONE ((DataValue){.kind = DATA_NONE})
#define NUMBER(number_) ((DataValue){.kind = DATA_NUMBER, .number = (number_)})
#define TRUTH(number_) ((DataValue){.kind = DATA_TRUTH, .number = (number_)})
#define TEXT(text_) ((DataValue){.kind = DATA_TEXT, .text = (text_)})
#define OPEN ((DataValue){.kind = DATA_OPEN})
#define ITEMS(items_) ((DataValue){.kind = DATA_ITEMS, .items = (items_)})
#define VALUES(values_) (values_), (unsigned int)(EMBED_SIZEOF(values_) / EMBED_SIZEOF((values_)[0]))

static StatementWord word_of(const char *text)
{
    // a word of a ruleset is below REDDO2D_RULE_BYTES
    return (StatementWord){text, (text != EMBED_NULL) ? (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg,
                                                                                 .src = text, .cap = REDDO2D_RULE_BYTES)
                                                      : 0u};
}

// the bytes that the strings took from the place `from` on, without `quotes` bytes at each end
static StatementWord text_from(const SheetData *data, unsigned long long from, unsigned int quotes)
{
    const unsigned long long to = statement_put_bytes(data->texts);
    const int whole = (data->bytes != EMBED_NULL) && (to >= (from + (2ULL * quotes)));
    // a string of a sheet is a name or a note, far below 2^32 bytes
    return whole ? (StatementWord){data->bytes + from + quotes, (unsigned int)(to - from - (2ULL * quotes))}
                 : (StatementWord){EMBED_NULL, 0u};
}

static StatementWord text_quoted(SheetData *data, const char *text)
{
    const unsigned long long from = statement_put_bytes(data->texts);
    json_tree_json_quote(&(JsonTreeTextLengthCfg){.text = text, .length = pixel_length(text), .out = data->texts});
    return text_from(data, from, 1u);
}

// the leaf `value` as the member `key`
static void leaf_put(SheetData *data, StatementWord key, const DataValue *value)
{
    const unsigned long long from = statement_put_bytes(data->texts);
    unsigned int kind = JSON_VALUE;
    StatementWord text = {EMBED_NULL, 0u};
    switch (value->kind)
    {
    case DATA_NUMBER:
        mmgr_line_decimal_signed(data->texts, value->number);
        text = text_from(data, from, 0u);
        break;
    case DATA_TRUTH:
        text = word_of(pixel_word(PIXEL_WORDS_SHEET, DATA_FALSE + ((value->number != 0) ? 1u : 0u)));
        break;
    case DATA_COLOR:
        kind = JSON_STRING;
        mmgr_line_put(data->texts, pixel_word(PIXEL_WORDS_GPL, 1u));
        // the alpha goes last in the text, and the casts keep the 32 bits of a color
        mmgr_line_hex(data->texts,
                      (embed_u32)(((embed_u64)value->number << 8u) | (((embed_u64)value->number >> 24u) & 0xffULL)),
                      8u);
        text = text_from(data, from, 0u);
        break;
    default:
        kind = JSON_STRING;
        text = text_quoted(data, value->text);
        break;
    }
    (void)json_node_put(&data->tree, kind, key, text);
}

// The members of `record` from the values at `at` on, of `count` values. The answer is the count of the members
static unsigned int members_put(SheetData *data, const Reddo2dRuleRecord *record, const DataValue *values,
                                unsigned int count, unsigned int *at)
{
    unsigned int members = 0u;
    for (unsigned int each = 0u; (record != EMBED_NULL) && (each < record->rules) && (*at < count); each += 1u)
    {
        const Reddo2dRule *const rule = &data->rules->rules[record->first_rule + each];
        const DataValue *const value = &values[*at];
        const StatementWord key = word_of(rule->member);
        *at += 1u;
        if (value->kind == DATA_NONE)
        {
            continue;
        }
        members += 1u;
        if ((value->kind != DATA_OPEN) && (value->kind != DATA_ITEMS))
        {
            leaf_put(data, key, value);
            continue;
        }
        const Reddo2dRuleRecord *const inside = json_record_named(data->rules, rule->other);
        // the frames of a hash have their names as their keys
        const int list = (value->kind == DATA_ITEMS) && (value->number == 0);
        const unsigned int node =
            json_node_put(&data->tree, list ? JSON_LIST : JSON_OBJECT, key, (StatementWord){EMBED_NULL, 0u});
        const unsigned int children =
            (value->kind == DATA_ITEMS) ? value->items(data, inside) : members_put(data, inside, values, count, at);
        json_node_ended(&data->tree, node, children);
    }
    return members;
}

// an object with the key `key`, which is empty in a list
static void object_put(SheetData *data, StatementWord key, const Reddo2dRuleRecord *record, const DataValue *values,
                       unsigned int count)
{
    unsigned int at = 0u;
    const unsigned int node = json_node_put(&data->tree, JSON_OBJECT, key, (StatementWord){EMBED_NULL, 0u});
    json_node_ended(&data->tree, node, members_put(data, record, values, count, &at));
}

static void item_put(SheetData *data, const Reddo2dRuleRecord *record, const DataValue *values, unsigned int count)
{
    object_put(data, (StatementWord){EMBED_NULL, 0u}, record, values, count);
}

static DataValue note_color(const PixelNote *note)
{
    return (note->color != 0u) ? (DataValue){.kind = DATA_COLOR, .number = note->color} : NONE;
}

static DataValue note_text(const PixelNote *note)
{
    return (note->text[0] != '\0') ? TEXT(note->text) : NONE;
}

// ---- the objects ----

// the name of the part of the sheet by its template
static void part_named(const SheetData *data, const SheetPart *part, char *name)
{
    const PixelSheet *const sheet = data->sheet;
    const PixelSprite *const sprite = data->sprite;
    const char *format = sheet->format;
    if (format == EMBED_NULL)
    {
        format = pixel_word(PIXEL_WORDS_NAME, (part->layer != PIXEL_NONE) ? DATA_NAME_LAYER : DATA_NAME_FRAME);
    }
    const unsigned long long stem = pixel_path_stem(sheet->title);
    const char *const own = pixel_path_name(sheet->title);
    char title[DATA_NAME];
    // the name begins inside the path, and thus the count is not negative
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = title, .cap = DATA_NAME, .src = own);
    const unsigned long long length = stem - (unsigned long long)(own - sheet->title);
    title[(length < DATA_NAME) ? length : (DATA_NAME - 1u)] = '\0';
    PixelFill fill = {.value = {[PIXEL_PART_TITLE] = {PIXEL_FILL_TEXT, 0u, title},
                                [PIXEL_PART_FRAME] = {PIXEL_FILL_NUMBER, part->frame, EMBED_NULL},
                                [PIXEL_PART_TAG_FRAME] = {PIXEL_FILL_NUMBER, part->frame, EMBED_NULL}}};
    if (sheet->title[stem] != '\0')
    {
        fill.value[PIXEL_PART_EXTENSION] = (PixelFillValue){PIXEL_FILL_TEXT, 0u, sheet->title + stem + 1ULL};
    }
    // the names stay here until the line has them
    PixelLayer layer = {0};
    PixelLayer over = {0};
    PixelTag tag = {0};
    if (part->layer != PIXEL_NONE)
    {
        layer = pixel_layer(sprite, part->layer);
        fill.value[PIXEL_PART_LAYER] = (PixelFillValue){PIXEL_FILL_TEXT, 0u, layer.name};
        const unsigned int group = pixel_layer_parent(sprite, part->layer);
        if (group != PIXEL_NONE)
        {
            over = pixel_layer(sprite, group);
            fill.value[PIXEL_PART_GROUP] = (PixelFillValue){PIXEL_FILL_TEXT, 0u, over.name};
        }
    }
    // the smallest tag that has the frame
    unsigned int span = PIXEL_NONE;
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        const PixelTag read = pixel_tag(sprite, at);
        if ((part->frame >= read.from) && (part->frame <= read.to) && ((read.to - read.from) < span))
        {
            span = read.to - read.from;
            tag = read;
            fill.value[PIXEL_PART_TAG] = (PixelFillValue){PIXEL_FILL_TEXT, 0u, tag.name};
            fill.value[PIXEL_PART_TAG_FRAME].number = part->frame - tag.from;
        }
    }
    VerbaLinea line = mmgr_line_over(name, DATA_NAME);
    pixel_filled(&line, format, pixel_length(format), &fill);
    (void)mmgr_line_finish(&line);
}

static unsigned int frames_put(SheetData *data, const Reddo2dRuleRecord *record)
{
    const PixelSheet *const sheet = data->sheet;
    const embed_i64 scale = sheet->scale;
    const embed_i64 around = (embed_i64)sheet->extrude + sheet->inner;
    for (unsigned int at = 0u; at < data->count; at += 1u)
    {
        const SheetPart *const part = &data->part[at];
        // a frame with the pixels of another one has the place of that one
        const SheetPart *const put = &data->part[part->same];
        const Rect kept = part->kept;
        const int trimmed = (kept.width != (int)data->sprite->width) || (kept.height != (int)data->sprite->height);
        char name[DATA_NAME];
        part_named(data, part, name);
        const DataValue values[] = {(sheet->array != 0u) ? TEXT(name) : NONE,
                                    OPEN,
                                    NUMBER((put->x + around) * scale),
                                    NUMBER((put->y + around) * scale),
                                    NUMBER(kept.width * scale),
                                    NUMBER(kept.height * scale),
                                    TRUTH(0),
                                    TRUTH(trimmed),
                                    OPEN,
                                    NUMBER(kept.x * scale),
                                    NUMBER(kept.y * scale),
                                    NUMBER(kept.width * scale),
                                    NUMBER(kept.height * scale),
                                    OPEN,
                                    NUMBER(data->sprite->width * scale),
                                    NUMBER(data->sprite->height * scale),
                                    NONE,
                                    NONE,
                                    NONE,
                                    NONE,
                                    NUMBER(pixel_duration(data->sprite, part->frame))};
        const StatementWord key = (sheet->array != 0u) ? (StatementWord){EMBED_NULL, 0u} : text_quoted(data, name);
        object_put(data, key, record, VALUES(values));
    }
    return data->count;
}

static unsigned int tags_put(SheetData *data, const Reddo2dRuleRecord *record)
{
    for (unsigned int at = 0u; at < data->sprite->tags; at += 1u)
    {
        const PixelTag tag = pixel_tag(data->sprite, at);
        const DataValue values[] = {TEXT(tag.name),
                                    NUMBER(tag.from),
                                    NUMBER(tag.to),
                                    TEXT(pixel_word(PIXEL_WORDS_DIRECTION, tag.direction)),
                                    (tag.repeat != 0u) ? NUMBER(tag.repeat) : NONE,
                                    note_color(&tag.note),
                                    note_text(&tag.note)};
        item_put(data, record, VALUES(values));
    }
    return data->sprite->tags;
}

// whether the cel has a thing that the JSON tells
static int cel_told(const PixelCel *cel)
{
    return (cel->image != EMBED_NULL) &&
           ((cel->opacity != 255u) || (cel->z != 0) || (cel->note.color != 0u) || (cel->note.text[0] != '\0'));
}

static unsigned int cels_put(SheetData *data, const Reddo2dRuleRecord *record)
{
    unsigned int count = 0u;
    for (unsigned int frame = 0u; frame < data->sprite->frames; frame += 1u)
    {
        const PixelCel cel = pixel_cel(data->sprite, data->inside, frame);
        if (!cel_told(&cel))
        {
            continue;
        }
        const DataValue values[] = {NUMBER(frame), NUMBER(cel.opacity), (cel.z != 0) ? NUMBER(cel.z) : NONE,
                                    note_color(&cel.note), note_text(&cel.note)};
        item_put(data, record, VALUES(values));
        count += 1u;
    }
    return count;
}

static unsigned int layers_put(SheetData *data, const Reddo2dRuleRecord *record)
{
    const PixelSprite *const sprite = data->sprite;
    for (unsigned int at = 0u; at < sprite->layers; at += 1u)
    {
        const PixelLayer layer = pixel_layer(sprite, at);
        const int group = layer.type == PIXEL_LAYER_GROUP;
        const unsigned int holder = pixel_layer_parent(sprite, at);
        const PixelLayer over = pixel_layer(sprite, holder);
        int told = 0;
        for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
        {
            const PixelCel cel = pixel_cel(sprite, at, frame);
            told = told || cel_told(&cel);
        }
        data->inside = at;
        const DataValue values[] = {TEXT(layer.name),
                                    (holder != PIXEL_NONE) ? TEXT(over.name) : NONE,
                                    group ? NONE : NUMBER(layer.opacity),
                                    group ? NONE : TEXT(pixel_word(PIXEL_WORDS_BLEND, layer.blend)),
                                    note_color(&layer.note),
                                    note_text(&layer.note),
                                    told ? ITEMS(cels_put) : NONE};
        item_put(data, record, VALUES(values));
    }
    return sprite->layers;
}

static unsigned int keys_put(SheetData *data, const Reddo2dRuleRecord *record)
{
    const PixelSprite *const sprite = data->sprite;
    const unsigned int group = pixel_slice(sprite, data->inside).group;
    unsigned int count = 0u;
    for (unsigned int at = data->inside; (at < sprite->slices) && (pixel_slice(sprite, at).group == group); at += 1u)
    {
        const PixelSlice key = pixel_slice(sprite, at);
        const DataValue frame[] = {NUMBER(key.frame),     OPEN,
                                   NUMBER(key.box.x),     NUMBER(key.box.y),
                                   NUMBER(key.box.width), NUMBER(key.box.height)};
        const DataValue center[] = {OPEN, NUMBER(key.center.x), NUMBER(key.center.y), NUMBER(key.center.width),
                                    NUMBER(key.center.height)};
        const DataValue pivot[] = {OPEN, NUMBER(key.pivot_x), NUMBER(key.pivot_y)};
        DataValue values[16];
        unsigned int put = 6u;
        pixel_copy(values, frame, EMBED_SIZEOF(frame));
        values[put] = NONE;
        if ((key.flags & PIXEL_SLICE_CENTER) != 0u)
        {
            pixel_copy(values + put, center, EMBED_SIZEOF(center));
            put += 4u;
        }
        put += 1u;
        values[put] = NONE;
        if ((key.flags & PIXEL_SLICE_PIVOT) != 0u)
        {
            pixel_copy(values + put, pivot, EMBED_SIZEOF(pivot));
            put += 2u;
        }
        item_put(data, record, values, put + 1u);
        count += 1u;
    }
    return count;
}

static unsigned int slices_put(SheetData *data, const Reddo2dRuleRecord *record)
{
    const PixelSprite *const sprite = data->sprite;
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < sprite->slices; at += 1u)
    {
        const PixelSlice slice = pixel_slice(sprite, at);
        if ((at != 0u) && (pixel_slice(sprite, at - 1u).group == slice.group))
        {
            continue;
        }
        data->inside = at;
        const DataValue values[] = {TEXT(slice.name), note_color(&slice.note), note_text(&slice.note), ITEMS(keys_put)};
        item_put(data, record, VALUES(values));
        count += 1u;
    }
    return count;
}

// the whole tree, its root the first record of the ruleset
static void root_put(SheetData *data)
{
    const PixelSheet *const sheet = data->sheet;
    data->tree.count = 0u;
    const DataValue frames = {.kind = DATA_ITEMS, .number = (sheet->array == 0u) ? 1 : 0, .items = frames_put};
    const embed_i64 scale = sheet->scale;
    char scaled[24];
    VerbaLinea line = mmgr_line_over(scaled, EMBED_SIZEOF(scaled));
    mmgr_line_decimal(&line, sheet->scale, 1u);
    (void)mmgr_line_finish(&line);
    const DataValue values[] = {frames,
                                NONE,
                                NONE,
                                OPEN,
                                TEXT(pixel_word(PIXEL_WORDS_SHEET, DATA_APP)),
                                TEXT(pixel_word(PIXEL_WORDS_SHEET, DATA_VERSION)),
                                (sheet->image != EMBED_NULL) ? TEXT(pixel_path_name(sheet->image)) : NONE,
                                TEXT(pixel_word(PIXEL_WORDS_SHEET, DATA_FORMAT)),
                                OPEN,
                                NUMBER(data->width * scale),
                                NUMBER(data->height * scale),
                                TEXT(scaled),
                                NONE,
                                NONE,
                                NONE,
                                (sheet->list_tags != 0u) ? ITEMS(tags_put) : NONE,
                                (sheet->list_layers != 0u) ? ITEMS(layers_put) : NONE,
                                (sheet->list_slices != 0u) ? ITEMS(slices_put) : NONE};
    item_put(data, &data->rules->records[0], VALUES(values));
}

int pixel_sheet_data_written(const PixelSprite *sprite, const PixelSheet *sheet, const SheetPart *part,
                             unsigned int count, int width, int height)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int at = 0u;
    if ((pixel_word(PIXEL_WORDS_SHEET, DATA_FORMAT) == EMBED_NULL) ||
        (EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = json_text_ruleset(REDDO2D_JSON_TEXTUREPACKER, 0u),
                    .rules = &rules, .owner = PIXEL_OWNER, .cell_out = &cell, .line_out = &at) != REDDO2D_READ))
    {
        return 0;
    }
    Reddo2dShadow counted;
    pixel_out_begun(&counted);
    SheetData data = {.sprite = sprite,
                      .sheet = sheet,
                      .part = part,
                      .count = count,
                      .width = width,
                      .height = height,
                      .rules = &rules,
                      .texts = &counted.line};
    root_put(&data);
    const unsigned long long size = reddo2d_shadow_size(&counted);
    reddo2d_shadow_ended(&counted);
    char *const bytes = (char *)pixel_work(size + 1ULL);
    JsonNode *const nodes = (JsonNode *)pixel_work((unsigned long long)data.tree.count * EMBED_SIZEOF(JsonNode));
    int whole = (bytes != EMBED_NULL) && (nodes != EMBED_NULL);
    if (whole)
    {
        VerbaLinea texts = mmgr_line_over(bytes, size + 1ULL);
        data.texts = &texts;
        data.bytes = bytes;
        data.tree = (JsonTree){.nodes = nodes, .room = data.tree.count};
        root_put(&data);
        json_tree_ruled(&data.tree, &rules);
        const JsonForm form = {.rules = &rules, .owner = PIXEL_OWNER, .variant = DATA_FORM_ASEPRITE, .tail = 1u};
        Reddo2dShadow out;
        pixel_out_begun(&out);
        json_tree_put(&form, &data.tree, &out, 0ULL);
        whole = pixel_out_filed(&out, sheet->data);
    }
    pixel_cell_free(bytes);
    pixel_cell_free(nodes);
    g_platform_guard->buf_release(cell, PIXEL_OWNER);
    return whole;
}

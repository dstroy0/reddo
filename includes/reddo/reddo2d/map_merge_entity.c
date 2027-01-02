// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_merge_entity.c: the entities of a level of LDtk and their fields against the objects of its map (map_merge.h).
//
// An entity that changed keeps its members, with the numbers of its object. A new object is a copy of the entity whose
// id it has as a property, as Tiled copies that too. Else it is a copy of one of its type, or one from the definition
// of that type. It has an id of its own.
//
// LDtk reads a field from the values of its editor. The value beside them is for other programs, and both change here
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/blake3/blake3.h"
#include "map_merge_internal.h"
#include "memoria_operor/memoria_operor.h"

// An entity by the numbers of its object, and the object. `fresh` is 1 for one with an id of its own
typedef struct
{
    double x;
    double y;
    double width;
    double height;
    const MergeEntry *given;
    int fresh;
} MergeEntity;

// The value of the property `name` of the object or of the map whose properties begin at `from`, with EMBED_NULL for
// its text where there is none
static StatementWord entity_property(const MergeMap *map, unsigned int from, StatementWord name)
{
    RoomStatement inside;
    StatementWord key;
    StatementWord found = {EMBED_NULL, 0u};
    unsigned int next = from;
    while ((found.text == EMBED_NULL) && room_property_next(&map->room, &next, &inside, &key))
    {
        const StatementWord own = room_value(&inside, MAP_WORD_NAME);
        const int is = (own.length == name.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text,
                                                                  .other = name.text, .bytes = name.length) == 0);
        // Tiled puts a text of more than one line into the body of its property
        found = !is ? found
                    : (inside.body ? map_carry_lines(map->room.args->text, map->room.args->length, inside.next)
                                   : room_value(&inside, MAP_WORD_VALUE));
    }
    return found;
}

// Whether the text `one` of the project and the text `other` of a map are the same value of the type `type`. Tiled can
// write a number with other digits, and a color with its alpha
static int field_same(const Merge *merge, StatementWord type, StatementWord one, StatementWord other)
{
    double numbers[2] = {0.0, 0.0};
    if ((convert_type(type) == CONVERT_TYPE_COLOR))
    {
        return room_color(one, -1.0) == room_color(other, -2.0);
    }
    if (((convert_type(type) == CONVERT_TYPE_INT) || (convert_type(type) == CONVERT_TYPE_FLOAT)) &&
        (statement_number(one, &numbers[0]) == REDDO2D_READ) && (statement_number(other, &numbers[1]) == REDDO2D_READ))
    {
        return merge_near(numbers[0], numbers[1]);
    }
    // the two texts can have another entity for one byte, and both become the text of a JSON file. The longest form of
    // a byte has 6 bytes, and the shown form of the first text is one more
    const CellOwner *const owner = merge->args->owner;
    const embed_word bound = (((embed_word)one.length + other.length) * 6u) + 16u;
    char *const cells = (char *)g_platform_guard->temporary_buf_alloc(bound * 3u, owner);
    if (cells == EMBED_NULL)
    {
        merge_noted(merge, type, "reddo2d.note.value-memory");
        return 1;
    }
    VerbaLinea shown = mmgr_line_over(cells, bound);
    map_carry_json_shown(&shown, one);
    VerbaLinea lines[2] = {mmgr_line_over(cells + bound, bound), mmgr_line_over(cells + (2u * bound), bound)};
    // the lengths are below the bound, which the texts of a file give
    map_carry_json_put(&lines[0], (StatementWord){cells, (unsigned int)mmgr_line_finish(&shown)});
    map_carry_json_put(&lines[1], other);
    const embed_word lengths[2] = {mmgr_line_finish(&lines[0]), mmgr_line_finish(&lines[1])};
    const int same =
        (lengths[0] == lengths[1]) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = cells + bound,
                                                  .other = cells + (2u * bound), .bytes = lengths[0]) == 0);
    g_platform_guard->buf_release(cells, owner);
    return same;
}

// the hex digit of `digit`, a letter in capitals as LDtk writes it
static void field_digit_put(VerbaLinea *line, embed_u32 digit)
{
    // the digit is below 16
    mmgr_line_ch(line, (char)((digit < 10u) ? ('0' + digit) : ('A' + (digit - 10u))));
}

// The value `value` of a field of the type `type` as the member `key`. EMBED_NULL for its text is no value. With
// `editor` it is that of the editor, which has a color as its number
static void field_value_put(Merge *merge, StatementWord key, StatementWord type, StatementWord value, int editor)
{
    const int number = (convert_type(type) == CONVERT_TYPE_INT) || (convert_type(type) == CONVERT_TYPE_FLOAT) ||
                       (convert_type(type) == CONVERT_TYPE_BOOL);
    unsigned int at = 0u;
    if (value.text == EMBED_NULL)
    {
        merge_value(merge, JSON_VALUE, key, convert_word(map_word_at(MAP_WORD_NULL)));
        return;
    }
    VerbaLinea *const line = merge_words(merge, &at);
    if ((convert_type(type) == CONVERT_TYPE_COLOR))
    {
        // the read gives a color below 32 bits, with the red in its low byte
        const embed_u32 bits = (embed_u32)room_color(value, 0.0);
        const embed_u32 parts[] = {bits & 0xffu, (bits >> 8u) & 0xffu, (bits >> 16u) & 0xffu};
        if (editor)
        {
            mmgr_line_decimal(line, (parts[0] << 16u) | (parts[1] << 8u) | parts[2], 1u);
        }
        else
        {
            mmgr_line_ch(line, '#');
            for (unsigned int each = 0u; each < 3u; each += 1u)
            {
                field_digit_put(line, parts[each] >> 4u);
                field_digit_put(line, parts[each] & 15u);
            }
        }
        merge_words_ended(merge, editor ? JSON_VALUE : JSON_STRING, key, at);
        return;
    }
    if (number)
    {
        (void)mmgr_line_put_n(line, value.text, value.length);
    }
    else
    {
        map_carry_json_put(line, value);
    }
    merge_words_ended(merge, number ? JSON_VALUE : JSON_STRING, key, at);
}

// The number of a field of the type `type` as the list `key` with it alone
static void field_numbers_put(Merge *merge, StatementWord key, StatementWord type, StatementWord value)
{
    unsigned int at = 0u;
    VerbaLinea *const line = merge_words(merge, &at);
    if ((convert_type(type) == CONVERT_TYPE_COLOR))
    {
        // the read gives a color below 32 bits, and the editor has the red in the high byte
        const embed_u32 bits = (embed_u32)room_color(value, 0.0);
        mmgr_line_decimal(line, ((bits & 0xffu) << 16u) | (bits & 0xff00u) | ((bits >> 16u) & 0xffu), 1u);
    }
    else
    {
        (void)mmgr_line_put_n(line, value.text, value.length);
    }
    merge_words_ended(merge, JSON_NUMBERS, key, at);
}

// The value `value` of a field of the type `type` as the list `key` of the values of its editor
static void field_editor_put(Merge *merge, StatementWord key, StatementWord type, StatementWord value)
{
    const StatementWords *const kinds = map_words(MAP_WORDS_EDITOR);
    const StatementWord params = convert_word(map_word_at(MAP_WORD_PARAMS));
    const StatementWord none = {"", 0u};
    const unsigned int code = convert_type(type);
    merge_open(merge, JSON_LIST, key);
    if (value.text == EMBED_NULL)
    {
        field_value_put(merge, none, type, value, 1);
        merge_close(merge);
        return;
    }
    merge_open(merge, JSON_OBJECT, none);
    merge_value(merge, JSON_STRING, convert_word(map_word_at(MAP_WORD_ID)),
                convert_word((code < kinds->count) ? kinds->words[code] : ""));
    if ((convert_type(type) == CONVERT_TYPE_INT) || (convert_type(type) == CONVERT_TYPE_FLOAT) ||
        (convert_type(type) == CONVERT_TYPE_COLOR))
    {
        // a list of numbers is one value of the tree
        field_numbers_put(merge, params, type, value);
    }
    else
    {
        merge_open(merge, JSON_LIST, params);
        field_value_put(merge, none, type, value, 1);
        merge_close(merge);
    }
    merge_close(merge);
    merge_close(merge);
}

// The field at the node `field`. `value` is its new value, and with EMBED_NULL for its text it has none. With `kept` it
// goes as it is
static void field_put(Merge *merge, unsigned int field, StatementWord value, int kept)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const StatementWord type = convert_text(merge->convert, field, MAP_WORD_TYPE);
    if (kept)
    {
        merge_copy(merge, field);
        return;
    }
    merge_open(merge, JSON_OBJECT, nodes[field].key);
    for (unsigned int child = field + 1u; child < nodes[field].next; child = nodes[child].next)
    {
        const StatementWord key = nodes[child].key;
        if (json_word_is(key, map_word_at(MAP_WORD_OWN_VALUE)))
        {
            field_value_put(merge, key, type, value, 0);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_EDITOR_VALUES)))
        {
            field_editor_put(merge, key, type, value);
        }
        else
        {
            merge_copy(merge, child);
        }
    }
    merge_close(merge);
}

// The value that the conversion shows for the field at the node `field`. Its text is EMBED_NULL for a value that Tiled
// does not have, as a list
static StatementWord field_shown(const Merge *merge, unsigned int field)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int value = convert_member(merge->convert, field, MAP_WORD_VALUE);
    const int shows =
        (value != REDDO2D_NONE) &&
        ((nodes[value].kind == JSON_STRING) ||
         ((nodes[value].kind == JSON_VALUE) && !json_word_is(nodes[value].text, map_word_at(MAP_WORD_NULL))));
    return shows ? nodes[value].text : (StatementWord){EMBED_NULL, 0u};
}

// Whether the field at the node `field` can have one value in Tiled: a list or an object can not
static int field_single(const Merge *merge, unsigned int field)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int value = convert_member(merge->convert, field, MAP_WORD_VALUE);
    const StatementWord type = convert_text(merge->convert, field, MAP_WORD_TYPE);
    const StatementWord array = convert_word(map_word_at(MAP_WORD_ARRAY));
    const int listed = (type.length > array.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = type.text,
                                                                   .other = array.text, .bytes = array.length) == 0);
    const int object = map_words_code(MAP_WORDS_WHOLE, type) != REDDO2D_NONE;
    return !listed && !object &&
           ((value == REDDO2D_NONE) || (nodes[value].kind == JSON_STRING) || (nodes[value].kind == JSON_VALUE));
}

// Whether the field at the node `field` has another value in the properties of the map that comes back, which begin at
// `from`. The value goes into `value`
static int field_changed(const Merge *merge, unsigned int field, unsigned int from, StatementWord *value)
{
    const StatementWord shown = field_shown(merge, field);
    *value = entity_property(&merge->given, from, convert_text(merge->convert, field, MAP_WORD_NAME));
    if (!field_single(merge, field) || ((shown.text == EMBED_NULL) && (value->text == EMBED_NULL)))
    {
        return 0;
    }
    return (shown.text == EMBED_NULL) || (value->text == EMBED_NULL) ||
           !field_same(merge, convert_text(merge->convert, field, MAP_WORD_TYPE), shown, *value);
}

// a note for each property at `from` that the list of fields at `list` does not have
static void fields_noted(const Merge *merge, unsigned int from, unsigned int list)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    RoomStatement inside;
    StatementWord key;
    unsigned int next = from;
    while (room_property_next(&merge->given.room, &next, &inside, &key))
    {
        const StatementWord name = room_value(&inside, MAP_WORD_NAME);
        int known = json_word_is(name, map_word_at(MAP_WORD_ENTITY_IID));
        for (unsigned int field = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
             (list != REDDO2D_NONE) && !known && (field < nodes[list].next); field = nodes[field].next)
        {
            const StatementWord own = convert_text(merge->convert, field, MAP_WORD_NAME);
            known = field_single(merge, field) && (own.length == name.length) &&
                    (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = name.text, .bytes = own.length) == 0);
        }
        if (!known)
        {
            merge_noted(merge, name, "reddo2d.note.field-missing");
        }
    }
}

// the whole number nearest to `number`, as LDtk has whole pixels
static double entity_whole(double number)
{
    // the places of a map are below 2^53
    const double up = number + 0.5;
    const long long down = (long long)up;
    return (double)(((double)down > up) ? (down - 1) : down);
}

// An id of the form of LDtk for the object `entity` of the level, from the ids of the two, as the member `key`
static void entity_id_put(Merge *merge, StatementWord key, const MergeEntity *entity)
{
    Blake3 digest;
    unsigned char bytes[BLAKE3_BYTES];
    unsigned int begun = 0u;
    const StatementWord level = convert_text(merge->convert, merge->level, MAP_WORD_IID);
    const StatementWord name = convert_text(merge->convert, merge->level, MAP_WORD_NAME);
    blake3_begun(&digest);
    blake3_taken(&digest, level.text, level.length);
    blake3_taken(&digest, name.text, name.length);
    blake3_taken(&digest, &entity->given->id, EMBED_SIZEOF(entity->given->id));
    blake3_digest(&digest, bytes);
    VerbaLinea *const line = merge_words(merge, &begun);
    for (unsigned int at = 0u; at < 16u; at += 1u)
    {
        mmgr_line_put(line, ((at == 4u) || (at == 6u) || (at == 8u) || (at == 10u)) ? "-" : "");
        mmgr_line_hex(line, bytes[at], 2u);
    }
    merge_words_ended(merge, JSON_STRING, key, begun);
}

// The member `key` of an entity by the numbers of its object, for the pivot `pivot_x` and `pivot_y`. 1, or 0 for a
// member that the object does not give
static int entity_member_put(Merge *merge, const ConvertTrace *trace, const MergeEntity *entity, StatementWord key,
                             double pivot_x, double pivot_y)
{
    const Convert *const convert = merge->convert;
    const double size = (double)convert_count(convert, trace->layer, MAP_WORD_TILEWIDTH);
    const double x = entity_whole(entity->x + (entity->width * pivot_x));
    const double y = entity_whole(entity->y + (entity->height * pivot_y));
    if (json_word_is(key, map_word_at(MAP_WORD_PX)))
    {
        merge_pair(merge, key, x, y);
    }
    else if (json_word_is(key, map_word_at(MAP_WORD_CELL)))
    {
        // the cell of a pivot at the right or at the bottom is that of the pixel before it, and LDtk cuts the part off
        const double across = (x - ((pivot_x == 1.0) ? 1.0 : 0.0)) / ((size > 0.0) ? size : 1.0);
        const double down = (y - ((pivot_y == 1.0) ? 1.0 : 0.0)) / ((size > 0.0) ? size : 1.0);
        merge_pair(merge, key, (double)(long long)across, (double)(long long)down);
    }
    else if (json_word_is(key, map_word_at(MAP_WORD_WIDTH)) || json_word_is(key, map_word_at(MAP_WORD_HEIGHT)))
    {
        merge_number(merge, key,
                     entity_whole(json_word_is(key, map_word_at(MAP_WORD_WIDTH)) ? entity->width : entity->height));
    }
    else if (json_word_is(key, map_word_at(MAP_WORD_WORLD_X)) || json_word_is(key, map_word_at(MAP_WORD_WORLD_Y)))
    {
        const int across = json_word_is(key, map_word_at(MAP_WORD_WORLD_X));
        merge_number(merge, key,
                     convert_number(convert, merge->level, across ? MAP_WORD_X : MAP_WORD_Y, 0u, 0.0) +
                         (across ? x : y));
    }
    else if (json_word_is(key, map_word_at(MAP_WORD_IID)) && entity->fresh)
    {
        entity_id_put(merge, key, entity);
    }
    else
    {
        return 0;
    }
    return 1;
}

// The entity at the node `node` with what its object gives. The properties of the object begin at `from`
static void entity_put(Merge *merge, const ConvertTrace *trace, unsigned int node, const MergeEntity *entity,
                       unsigned int from)
{
    const Convert *const convert = merge->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const StatementWord none = {"", 0u};
    const double pivot_x = convert_number(convert, node, MAP_WORD_PIVOT, 0u, 0.0);
    const double pivot_y = convert_number(convert, node, MAP_WORD_PIVOT, 1u, 0.0);
    merge_open(merge, JSON_OBJECT, none);
    for (unsigned int child = node + 1u; child < nodes[node].next; child = nodes[child].next)
    {
        const StatementWord key = nodes[child].key;
        // a level of a world in one row has no place there, and its entities have none too
        const int nothing =
            (nodes[child].kind == JSON_VALUE) && json_word_is(nodes[child].text, map_word_at(MAP_WORD_NULL));
        if (json_word_is(key, map_word_at(MAP_WORD_FIELD_INSTANCES)) && (nodes[child].kind == JSON_LIST))
        {
            merge_open(merge, JSON_LIST, key);
            for (unsigned int field = child + 1u; field < nodes[child].next; field = nodes[field].next)
            {
                StatementWord value;
                const int changed = field_changed(merge, field, from, &value);
                field_put(merge, field, value, !changed);
            }
            merge_close(merge);
        }
        else if (nothing || !entity_member_put(merge, trace, entity, key, pivot_x, pivot_y))
        {
            merge_copy(merge, child);
        }
    }
    merge_close(merge);
    fields_noted(merge, from, convert_member(convert, node, MAP_WORD_FIELDS));
}

// the numbers of the object at `entry` of the map `map` into `entity`, with its statement into `statement`
static int entity_read(const MergeMap *map, const MergeEntry *entry, MergeEntity *entity, RoomStatement *statement)
{
    if (room_statement(&map->room, entry->at, statement) != REDDO2D_READ)
    {
        return 0;
    }
    *entity = (MergeEntity){room_number(statement, MAP_WORD_X, 0.0),
                            room_number(statement, MAP_WORD_Y, 0.0),
                            room_number(statement, MAP_WORD_WIDTH, 0.0),
                            room_number(statement, MAP_WORD_HEIGHT, 0.0),
                            entry,
                            0};
    return 1;
}

static StatementWord entity_type(const RoomStatement *statement)
{
    const StatementWord type = room_value(statement, MAP_WORD_TYPE);
    return (type.length != 0u) ? type : room_value(statement, MAP_WORD_CLASS);
}

void merge_entity(Merge *merge, const ConvertTrace *trace, const MergeEntry *own, const MergeEntry *given)
{
    RoomStatement statement;
    MergeEntity before;
    MergeEntity after;
    if (!entity_read(&merge->own, own, &before, &statement))
    {
        return;
    }
    if (given == EMBED_NULL)
    {
        merge_edit(merge, trace->node, MERGE_PLACE);
        merge_edit_ended(merge);
        return;
    }
    if (!entity_read(&merge->given, given, &after, &statement))
    {
        return;
    }
    const StatementWord name = convert_text(merge->convert, trace->node, MAP_WORD_NAME);
    const StatementWord type = entity_type(&statement);
    if ((type.length != name.length) ||
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = type.text, .other = name.text, .bytes = name.length) != 0))
    {
        merge_noted(merge, name, "reddo2d.note.entity-type");
    }
    if (room_number(&statement, MAP_WORD_ROTATION, 0.0) != 0.0)
    {
        merge_noted(merge, name, "reddo2d.note.entity-turn");
    }
    const unsigned int from = room_properties(&merge->given.room, &statement);
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int list = convert_member(merge->convert, trace->node, MAP_WORD_FIELDS);
    int changed = !merge_near(before.x, after.x) || !merge_near(before.y, after.y) ||
                  !merge_near(before.width, after.width) || !merge_near(before.height, after.height);
    for (unsigned int field = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && !changed && (field < nodes[list].next); field = nodes[field].next)
    {
        StatementWord value;
        changed = field_changed(merge, field, from, &value);
    }
    if (!changed)
    {
        fields_noted(merge, from, list);
        return;
    }
    if (json_child(merge->convert->tree, trace->node, map_word_at(MAP_WORD_PX)) == REDDO2D_NONE)
    {
        merge_noted(merge, name, "reddo2d.note.entity-place");
        return;
    }
    merge_edit(merge, trace->node, MERGE_PLACE);
    entity_put(merge, trace, trace->node, &after, from);
    merge_edit_ended(merge);
}

// The entity that the member with the code `key` and the text `text` tells, the first one of the level or of its
// project, REDDO2D_NONE for none
static unsigned int entity_like(const Merge *merge, unsigned int key, StatementWord text)
{
    const JsonTree *const tree = merge->convert->tree;
    for (unsigned int at = 0u; (text.length != 0u) && (at < tree->count); at += 1u)
    {
        const int entity = (tree->nodes[at].record != EMBED_NULL) &&
                           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = tree->nodes[at].record->name,
                                      .other = map_word_at(MAP_WORD_OBJECT), .cap = REDDO2D_RULE_BYTES);
        if (entity)
        {
            const StatementWord own = convert_text(merge->convert, at, key);
            if ((own.length == text.length) &&
                (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = text.text, .bytes = text.length) == 0))
            {
                return at;
            }
        }
    }
    return REDDO2D_NONE;
}

// The entity of the id `id`, which is its own one, or `#` and the number of its object in the level. REDDO2D_NONE is
// none
static unsigned int entity_from(const Merge *merge, StatementWord id)
{
    double number = 0.0;
    if ((id.length < 2u) || (id.text[0] != '#') ||
        (statement_number((StatementWord){id.text + 1, id.length - 1u}, &number) != REDDO2D_READ))
    {
        return entity_like(merge, MAP_WORD_IID, id);
    }
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = 0u; at < merge->trace_count; at += 1u)
    {
        const ConvertTrace *const trace = &merge->trace[at];
        found = ((trace->kind == CONVERT_ENTITY) && ((double)trace->id == number)) ? trace->node : found;
    }
    return found;
}

// a new entity from its definition at the node `definition` of the project of `defs`. LDtk gives it its fields at the
// next read
static void entity_defined_put(Merge *merge, const ConvertTrace *trace, const Convert *defs, unsigned int definition,
                               MergeEntity *entity)
{
    // the members are those of the document, in the order of the files
    const StatementWords *const keys = map_words(MAP_WORDS_ENTITY_MEMBERS);
    const StatementWord none = {"", 0u};
    const double pivot_x = convert_number(defs, definition, MAP_WORD_PIVOT_X, 0u, 0.0);
    const double pivot_y = convert_number(defs, definition, MAP_WORD_PIVOT_Y, 0u, 0.0);
    // an object of Tiled with no size has that of the definition
    entity->width = (entity->width > 0.0) ? entity->width : convert_number(defs, definition, MAP_WORD_WIDTH, 0u, 16.0);
    entity->height =
        (entity->height > 0.0) ? entity->height : convert_number(defs, definition, MAP_WORD_HEIGHT, 0u, 16.0);
    merge_open(merge, JSON_OBJECT, none);
    for (unsigned int at = 0u; at < keys->count; at += 1u)
    {
        const StatementWord key = convert_word(keys->words[at]);
        if (entity_member_put(merge, trace, entity, key, pivot_x, pivot_y))
        {
            continue;
        }
        if (json_word_is(key, map_word_at(MAP_WORD_OWN_PIVOT)))
        {
            merge_pair(merge, key, pivot_x, pivot_y);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_TAGS)) ||
                 json_word_is(key, map_word_at(MAP_WORD_FIELD_INSTANCES)))
        {
            merge_open(merge, JSON_LIST, key);
            merge_close(merge);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_OWN_TILE)))
        {
            merge_value(merge, JSON_VALUE, key, convert_word(map_word_at(MAP_WORD_NULL)));
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_DEF_UID)))
        {
            merge_value(merge, JSON_VALUE, key, convert_text(defs, definition, MAP_WORD_UID));
        }
        else
        {
            merge_value(merge, JSON_STRING, key,
                        convert_text(defs, definition,
                                     json_word_is(key, map_word_at(MAP_WORD_OWN_IDENTIFIER)) ? MAP_WORD_IDENTIFIER
                                                                                             : MAP_WORD_COLOR));
        }
    }
    merge_close(merge);
}

// The definition of the entities of the name `name` in the project of `defs`, REDDO2D_NONE for none
static unsigned int entity_definition(const Convert *defs, StatementWord name)
{
    const JsonNode *const nodes = defs->tree->nodes;
    const unsigned int whole = convert_member(defs, 0u, MAP_WORD_DEFS);
    const unsigned int list = (whole != REDDO2D_NONE) ? convert_member(defs, whole, MAP_WORD_ENTITIES) : REDDO2D_NONE;
    for (unsigned int at = (list != REDDO2D_NONE) ? (list + 1u) : 0u; (list != REDDO2D_NONE) && (at < nodes[list].next);
         at = nodes[at].next)
    {
        const StatementWord own = convert_text(defs, at, MAP_WORD_IDENTIFIER);
        if ((own.length == name.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = name.text, .bytes = name.length) == 0))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

void merge_entity_new(Merge *merge, const ConvertTrace *trace, const MergeEntry *given)
{
    RoomStatement statement;
    MergeEntity entity;
    if (!entity_read(&merge->given, given, &entity, &statement))
    {
        return;
    }
    entity.fresh = 1;
    const StatementWord type = entity_type(&statement);
    const unsigned int from = room_properties(&merge->given.room, &statement);
    const StatementWord id = entity_property(&merge->given, from, convert_word(map_word_at(MAP_WORD_ENTITY_IID)));
    const unsigned int same = (id.text != EMBED_NULL) ? entity_from(merge, id) : REDDO2D_NONE;
    const StatementWord own = (same != REDDO2D_NONE) ? convert_text(merge->convert, same, MAP_WORD_NAME) : type;
    // a copy with another type is no longer like its first one
    const int alike =
        (same != REDDO2D_NONE) && (own.length == type.length) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = type.text, .bytes = own.length) == 0);
    const unsigned int node = alike ? same : entity_like(merge, MAP_WORD_NAME, type);
    const Convert *const defs = (merge->convert->defs != EMBED_NULL) ? merge->convert->defs : merge->convert;
    const unsigned int definition = entity_definition(defs, type);
    if (definition == REDDO2D_NONE)
    {
        merge_noted(merge, (type.length != 0u) ? type : room_value(&statement, MAP_WORD_NAME),
                    "reddo2d.note.entity-missing");
        return;
    }
    merge_edit(merge, trace->node, MERGE_NEW);
    if (node != REDDO2D_NONE)
    {
        entity_put(merge, trace, node, &entity, from);
    }
    else
    {
        entity_defined_put(merge, trace, defs, definition, &entity);
        fields_noted(merge, from, REDDO2D_NONE);
    }
    merge_edit_ended(merge);
}

void merge_level_fields(Merge *merge)
{
    RoomStatement statement;
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int list = convert_member(merge->convert, merge->level, MAP_WORD_FIELD_INSTANCES);
    if (room_statement(&merge->given.room, 0u, &statement) != REDDO2D_READ)
    {
        return;
    }
    const unsigned int from = room_properties(&merge->given.room, &statement);
    for (unsigned int field = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && (field < nodes[list].next); field = nodes[field].next)
    {
        StatementWord value;
        if (field_changed(merge, field, from, &value))
        {
            merge_edit(merge, field, MERGE_PLACE);
            field_put(merge, field, value, 0);
            merge_edit_ended(merge);
        }
    }
    fields_noted(merge, from, list);
}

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

// the property with the id of the entity that an object is from
#define ENTITY_ID "ldtk.iid"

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
        const StatementWord own = room_value(&inside, "name");
        const int is = (own.length == name.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text,
                                                                  .other = name.text, .bytes = name.length) == 0);
        found = is ? room_value(&inside, "value") : found;
    }
    return found;
}

// whether the type of a field is the word `word`
static int field_type_is(StatementWord type, const char *word)
{
    return json_word_is(type, word);
}

// Whether the text `one` of the project and the text `other` of a map are the same value of the type `type`. Tiled can
// write a number with other digits, and a color with its alpha
static int field_same(StatementWord type, StatementWord one, StatementWord other)
{
    double numbers[2] = {0.0, 0.0};
    if (field_type_is(type, "Color"))
    {
        return room_color(one, -1.0) == room_color(other, -2.0);
    }
    if ((field_type_is(type, "Int") || field_type_is(type, "Float")) &&
        (statement_number(one, &numbers[0]) == REDDO2D_READ) && (statement_number(other, &numbers[1]) == REDDO2D_READ))
    {
        return merge_near(numbers[0], numbers[1]);
    }
    // the two texts can have another entity for one byte
    char bytes[2][REDDO2D_CHAIN_BYTES * 8u];
    const StatementWord words[2] = {one, other};
    embed_word lengths[2] = {0u, 0u};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        VerbaLinea line = mmgr_line_over(bytes[at], EMBED_SIZEOF(bytes[at]));
        map_carry_back(&line, words[at]);
        lengths[at] = mmgr_line_finish(&line);
    }
    const int whole = (lengths[0] != 0u) || (one.length == 0u);
    // a text past the bound compares as its own bytes
    return whole
               ? ((lengths[0] == lengths[1]) &&
                  (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes[0], .other = bytes[1], .bytes = lengths[0]) == 0))
               : ((one.length == other.length) &&
                  (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0));
}

// The text `text` of a map as a value of the project. The bracket of XML is its byte there, and a line end is an escape
// of JSON
static void field_text_put(VerbaLinea *line, StatementWord text)
{
    static const struct
    {
        const char *part;
        unsigned int length;
        const char *word;
    } s_parts[] = {{"&lt;", 4u, "<"}, {"&gt;", 4u, ">"}, {"&#10;", 5u, "\\n"}, {"\n", 1u, "\\n"}, {"\r", 1u, ""}};
    unsigned int at = 0u;
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "&\n\r");
        (void)mmgr_line_put_n(line, text.text + at, plain);
        at += plain;
        unsigned int taken = 0u;
        for (unsigned int each = 0u; (taken == 0u) && (each < (EMBED_SIZEOF(s_parts) / EMBED_SIZEOF(s_parts[0])));
             each += 1u)
        {
            const int is = ((text.length - at) >= s_parts[each].length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = s_parts[each].part,
                                       .bytes = s_parts[each].length) == 0);
            mmgr_line_put(line, is ? s_parts[each].word : "");
            taken = is ? s_parts[each].length : 0u;
        }
        if ((taken == 0u) && (at < text.length))
        {
            // each other entity is one of the project too
            mmgr_line_ch(line, text.text[at]);
            taken = 1u;
        }
        at += taken;
    }
}

// The value `value` of a field of the type `type` as the member `key`. EMBED_NULL for its text is no value. With
// `editor` it is that of the editor, which has a color as its number
static void field_value_put(Merge *merge, StatementWord key, StatementWord type, StatementWord value, int editor)
{
    static const StatementWord s_null = {"null", 4u};
    const int number = field_type_is(type, "Int") || field_type_is(type, "Float") || field_type_is(type, "Bool");
    unsigned int at = 0u;
    if (value.text == EMBED_NULL)
    {
        merge_value(merge, JSON_VALUE, key, s_null);
        return;
    }
    VerbaLinea *const line = merge_words(merge, &at);
    if (field_type_is(type, "Color"))
    {
        // the read gives a color below 32 bits, with the red in its low byte
        const embed_u32 bits = (embed_u32)room_color(value, 0.0);
        const embed_u32 parts[] = {bits & 0xffu, (bits >> 8u) & 0xffu, (bits >> 16u) & 0xffu};
        static const char s_digits[] = "0123456789ABCDEF";
        if (editor)
        {
            mmgr_line_decimal(line, (parts[0] << 16u) | (parts[1] << 8u) | parts[2], 1u);
        }
        else
        {
            mmgr_line_ch(line, '#');
            for (unsigned int each = 0u; each < 3u; each += 1u)
            {
                mmgr_line_ch(line, s_digits[parts[each] >> 4u]);
                mmgr_line_ch(line, s_digits[parts[each] & 15u]);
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
        field_text_put(line, value);
    }
    merge_words_ended(merge, number ? JSON_VALUE : JSON_STRING, key, at);
}

// The number of a field of the type `type` as the list `key` with it alone
static void field_numbers_put(Merge *merge, StatementWord key, StatementWord type, StatementWord value)
{
    unsigned int at = 0u;
    VerbaLinea *const line = merge_words(merge, &at);
    if (field_type_is(type, "Color"))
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
    static const char *const s_kinds[][2] = {
        {"Int", "V_Int"}, {"Float", "V_Float"}, {"Bool", "V_Bool"}, {"Color", "V_Int"}};
    static const StatementWord s_id = {"id", 2u};
    static const StatementWord s_params = {"params", 6u};
    const StatementWord none = {"", 0u};
    const char *kind = "V_String";
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_kinds) / EMBED_SIZEOF(s_kinds[0])); at += 1u)
    {
        kind = field_type_is(type, s_kinds[at][0]) ? s_kinds[at][1] : kind;
    }
    merge_open(merge, JSON_LIST, key);
    if (value.text == EMBED_NULL)
    {
        field_value_put(merge, none, type, value, 1);
        merge_close(merge);
        return;
    }
    merge_open(merge, JSON_OBJECT, none);
    merge_value(merge, JSON_STRING, s_id, convert_word(kind));
    if (field_type_is(type, "Int") || field_type_is(type, "Float") || field_type_is(type, "Color"))
    {
        // a list of numbers is one value of the tree
        field_numbers_put(merge, s_params, type, value);
    }
    else
    {
        merge_open(merge, JSON_LIST, s_params);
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
    const StatementWord type = convert_text(merge->convert, field, "type");
    if (kept)
    {
        merge_copy(merge, field);
        return;
    }
    merge_open(merge, JSON_OBJECT, nodes[field].key);
    for (unsigned int child = field + 1u; child < nodes[field].next; child = nodes[child].next)
    {
        const StatementWord key = nodes[child].key;
        if (json_word_is(key, "__value"))
        {
            field_value_put(merge, key, type, value, 0);
        }
        else if (json_word_is(key, "realEditorValues"))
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
    const unsigned int value = convert_member(merge->convert, field, "value");
    const int shows =
        (value != REDDO2D_NONE) && ((nodes[value].kind == JSON_STRING) ||
                                    ((nodes[value].kind == JSON_VALUE) && !json_word_is(nodes[value].text, "null")));
    return shows ? nodes[value].text : (StatementWord){EMBED_NULL, 0u};
}

// Whether the field at the node `field` can have one value in Tiled: a list or an object can not
static int field_single(const Merge *merge, unsigned int field)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int value = convert_member(merge->convert, field, "value");
    const StatementWord type = convert_text(merge->convert, field, "type");
    static const char s_array[] = "Array";
    const unsigned int length = EMBED_SIZEOF(s_array) - 1u;
    const int listed = (type.length > length) &&
                       (EMBED_CALL(memor.cmp, MemoriaCfg, .src = type.text, .other = s_array, .bytes = length) == 0);
    const int object = field_type_is(type, "Point") || field_type_is(type, "EntityRef") || field_type_is(type, "Tile");
    return !listed && !object &&
           ((value == REDDO2D_NONE) || (nodes[value].kind == JSON_STRING) || (nodes[value].kind == JSON_VALUE));
}

// Whether the field at the node `field` has another value in the properties of the map that comes back, which begin at
// `from`. The value goes into `value`
static int field_changed(const Merge *merge, unsigned int field, unsigned int from, StatementWord *value)
{
    const StatementWord shown = field_shown(merge, field);
    *value = entity_property(&merge->given, from, convert_text(merge->convert, field, "name"));
    if (!field_single(merge, field) || ((shown.text == EMBED_NULL) && (value->text == EMBED_NULL)))
    {
        return 0;
    }
    return (shown.text == EMBED_NULL) || (value->text == EMBED_NULL) ||
           !field_same(convert_text(merge->convert, field, "type"), shown, *value);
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
        const StatementWord name = room_value(&inside, "name");
        int known = json_word_is(name, ENTITY_ID);
        for (unsigned int field = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
             (list != REDDO2D_NONE) && !known && (field < nodes[list].next); field = nodes[field].next)
        {
            const StatementWord own = convert_text(merge->convert, field, "name");
            known = field_single(merge, field) && (own.length == name.length) &&
                    (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = name.text, .bytes = own.length) == 0);
        }
        if (!known)
        {
            merge_noted(merge, name, "the project has no field for this property, and it stays out");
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
    const StatementWord level = convert_text(merge->convert, merge->level, "iid");
    const StatementWord name = convert_text(merge->convert, merge->level, "name");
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
    const double size = (double)convert_count(convert, trace->layer, "tilewidth");
    const double x = entity_whole(entity->x + (entity->width * pivot_x));
    const double y = entity_whole(entity->y + (entity->height * pivot_y));
    if (json_word_is(key, "px"))
    {
        merge_pair(merge, key, x, y);
    }
    else if (json_word_is(key, "__grid"))
    {
        // the cell of a pivot at the right or at the bottom is that of the pixel before it, and LDtk cuts the part off
        const double across = (x - ((pivot_x == 1.0) ? 1.0 : 0.0)) / ((size > 0.0) ? size : 1.0);
        const double down = (y - ((pivot_y == 1.0) ? 1.0 : 0.0)) / ((size > 0.0) ? size : 1.0);
        merge_pair(merge, key, (double)(long long)across, (double)(long long)down);
    }
    else if (json_word_is(key, "width") || json_word_is(key, "height"))
    {
        merge_number(merge, key, entity_whole(json_word_is(key, "width") ? entity->width : entity->height));
    }
    else if (json_word_is(key, "__worldX") || json_word_is(key, "__worldY"))
    {
        const int across = json_word_is(key, "__worldX");
        merge_number(merge, key, convert_number(convert, merge->level, across ? "x" : "y", 0u, 0.0) + (across ? x : y));
    }
    else if (json_word_is(key, "iid") && entity->fresh)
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
    const double pivot_x = convert_number(convert, node, "pivot", 0u, 0.0);
    const double pivot_y = convert_number(convert, node, "pivot", 1u, 0.0);
    merge_open(merge, JSON_OBJECT, none);
    for (unsigned int child = node + 1u; child < nodes[node].next; child = nodes[child].next)
    {
        const StatementWord key = nodes[child].key;
        // a level of a world in one row has no place there, and its entities have none too
        const int nothing = (nodes[child].kind == JSON_VALUE) && json_word_is(nodes[child].text, "null");
        if (json_word_is(key, "fieldInstances") && (nodes[child].kind == JSON_LIST))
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
    fields_noted(merge, from, convert_member(convert, node, "fields"));
}

// the numbers of the object at `entry` of the map `map` into `entity`, with its statement into `statement`
static int entity_read(const MergeMap *map, const MergeEntry *entry, MergeEntity *entity, RoomStatement *statement)
{
    if (room_statement(&map->room, entry->at, statement) != REDDO2D_READ)
    {
        return 0;
    }
    *entity = (MergeEntity){room_number(statement, "x", 0.0),
                            room_number(statement, "y", 0.0),
                            room_number(statement, "width", 0.0),
                            room_number(statement, "height", 0.0),
                            entry,
                            0};
    return 1;
}

static StatementWord entity_type(const RoomStatement *statement)
{
    const StatementWord type = room_value(statement, "type");
    return (type.length != 0u) ? type : room_value(statement, "class");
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
    const StatementWord name = convert_text(merge->convert, trace->node, "name");
    const StatementWord type = entity_type(&statement);
    if ((type.length != name.length) ||
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = type.text, .other = name.text, .bytes = name.length) != 0))
    {
        merge_noted(merge, name, "an entity keeps its type. Add another object for another type");
    }
    if (room_number(&statement, "rotation", 0.0) != 0.0)
    {
        merge_noted(merge, name, "LDtk has no turn of an entity, and it stays out");
    }
    const unsigned int from = room_properties(&merge->given.room, &statement);
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int list = convert_member(merge->convert, trace->node, "fields");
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
    if (json_child(merge->convert->tree, trace->node, "px") == REDDO2D_NONE)
    {
        merge_noted(merge, name, "a project of this version has another place for an entity. Save it in LDtk first");
        return;
    }
    merge_edit(merge, trace->node, MERGE_PLACE);
    entity_put(merge, trace, trace->node, &after, from);
    merge_edit_ended(merge);
}

// The entity that the member `key` with the text `text` tells, the first one of the level or of its project,
// REDDO2D_NONE for none
static unsigned int entity_like(const Merge *merge, const char *key, StatementWord text)
{
    const JsonTree *const tree = merge->convert->tree;
    for (unsigned int at = 0u; (text.length != 0u) && (at < tree->count); at += 1u)
    {
        const int entity = (tree->nodes[at].record != EMBED_NULL) &&
                           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = tree->nodes[at].record->name,
                                      .other = "object", .cap = REDDO2D_RULE_BYTES);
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
        return entity_like(merge, "iid", id);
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
    static const char *const s_keys[] = {"__identifier", "__grid",  "__pivot", "__tags", "__tile", "__smartColor",
                                         "iid",          "width",   "height",  "defUid", "px",     "fieldInstances",
                                         "__worldX",     "__worldY"};
    const StatementWord none = {"", 0u};
    const double pivot_x = convert_number(defs, definition, "pivotX", 0u, 0.0);
    const double pivot_y = convert_number(defs, definition, "pivotY", 0u, 0.0);
    // an object of Tiled with no size has that of the definition
    entity->width = (entity->width > 0.0) ? entity->width : convert_number(defs, definition, "width", 0u, 16.0);
    entity->height = (entity->height > 0.0) ? entity->height : convert_number(defs, definition, "height", 0u, 16.0);
    merge_open(merge, JSON_OBJECT, none);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_keys) / EMBED_SIZEOF(s_keys[0])); at += 1u)
    {
        const StatementWord key = convert_word(s_keys[at]);
        if (entity_member_put(merge, trace, entity, key, pivot_x, pivot_y))
        {
            continue;
        }
        if (json_word_is(key, "__pivot"))
        {
            merge_pair(merge, key, pivot_x, pivot_y);
        }
        else if (json_word_is(key, "__tags") || json_word_is(key, "fieldInstances"))
        {
            merge_open(merge, JSON_LIST, key);
            merge_close(merge);
        }
        else if (json_word_is(key, "__tile"))
        {
            merge_value(merge, JSON_VALUE, key, (StatementWord){"null", 4u});
        }
        else if (json_word_is(key, "defUid"))
        {
            merge_value(merge, JSON_VALUE, key, convert_text(defs, definition, "uid"));
        }
        else
        {
            merge_value(merge, JSON_STRING, key,
                        convert_text(defs, definition, json_word_is(key, "__identifier") ? "identifier" : "color"));
        }
    }
    merge_close(merge);
}

// The definition of the entities of the name `name` in the project of `defs`, REDDO2D_NONE for none
static unsigned int entity_definition(const Convert *defs, StatementWord name)
{
    const JsonNode *const nodes = defs->tree->nodes;
    const unsigned int whole = convert_member(defs, 0u, "defs");
    const unsigned int list = (whole != REDDO2D_NONE) ? convert_member(defs, whole, "entities") : REDDO2D_NONE;
    for (unsigned int at = (list != REDDO2D_NONE) ? (list + 1u) : 0u; (list != REDDO2D_NONE) && (at < nodes[list].next);
         at = nodes[at].next)
    {
        const StatementWord own = convert_text(defs, at, "identifier");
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
    const StatementWord id = entity_property(&merge->given, from, convert_word(ENTITY_ID));
    const unsigned int same = (id.text != EMBED_NULL) ? entity_from(merge, id) : REDDO2D_NONE;
    const StatementWord own = (same != REDDO2D_NONE) ? convert_text(merge->convert, same, "name") : type;
    // a copy with another type is no longer like its first one
    const int alike =
        (same != REDDO2D_NONE) && (own.length == type.length) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = type.text, .bytes = own.length) == 0);
    const unsigned int node = alike ? same : entity_like(merge, "name", type);
    const Convert *const defs = (merge->convert->defs != EMBED_NULL) ? merge->convert->defs : merge->convert;
    const unsigned int definition = entity_definition(defs, type);
    if (definition == REDDO2D_NONE)
    {
        merge_noted(merge, (type.length != 0u) ? type : room_value(&statement, "name"),
                    "the project has no entity of this type, and the object stays out");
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
    const unsigned int list = convert_member(merge->convert, merge->level, "fieldInstances");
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

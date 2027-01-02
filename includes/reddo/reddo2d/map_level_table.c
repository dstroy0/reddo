// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level_table.c: the tables of a new project of LDtk (map_level.h): their cells, and the definitions from them. The
// objects of one type are one entity, and the fields of one name and one kind are one definition
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_level_internal.h"
#include "memoria_operor/memoria_operor.h"

static int level_words_order(StatementWord one, StatementWord other)
{
    const unsigned int length = (one.length < other.length) ? one.length : other.length;
    const int bytes =
        (length != 0u) ? ((int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = length))
                       : 0;
    return (bytes != 0) ? bytes : ((one.length > other.length) - (one.length < other.length));
}

static int level_type_order(const void *left, const void *right)
{
    return level_words_order(((const LevelType *)left)->name, ((const LevelType *)right)->name);
}

static int level_id_order(const void *left, const void *right)
{
    const unsigned int one = ((const LevelId *)left)->id;
    const unsigned int other = ((const LevelId *)right)->id;
    return (one > other) - (one < other);
}

// the fields by what they belong to, by their names, by their kinds, and then by their order
static int level_field_order(const void *left, const void *right)
{
    const LevelField *const one = (const LevelField *)left;
    const LevelField *const other = (const LevelField *)right;
    const int owner = (one->owner > other->owner) - (one->owner < other->owner);
    const int name = level_words_order(one->word, other->word);
    const int kind = (one->kind > other->kind) - (one->kind < other->kind);
    const int tileset = (one->tileset > other->tileset) - (one->tileset < other->tileset);
    const int each = (one->each > other->each) - (one->each < other->each);
    return (owner != 0) ? owner : ((name != 0) ? name : ((kind != 0) ? kind : ((tileset != 0) ? tileset : each)));
}

// the fields by their objects, and then by their definitions
static int level_value_order(const void *left, const void *right)
{
    const LevelField *const one = (const LevelField *)left;
    const LevelField *const other = (const LevelField *)right;
    const int object = (one->object > other->object) - (one->object < other->object);
    const int definition = (one->definition > other->definition) - (one->definition < other->definition);
    return (object != 0) ? object : definition;
}

static unsigned int level_sorted(const Level *level, void *records, unsigned int count, embed_word size,
                                 int (*order)(const void *left, const void *right))
{
    void *const scratch = g_platform_guard->temporary_buf_alloc(((embed_word)count + 1u) * size, level->args->owner);
    if (scratch == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = records, .bytes = size, .scratch = scratch, .count = count,
                     .order = order);
    g_platform_guard->buf_release(scratch, level->args->owner);
    return REDDO2D_READ;
}

// The entities and the definitions of the fields from the objects and the fields. The answer is REDDO2D_READ, or
// REDDO2D_NO_CELL
unsigned int level_defined(Level *level)
{
    const char *const names = reddo2d_shadow_bytes(&level->words);
    if (names == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; at < level->objects_count; at += 1u)
    {
        level->types[at] = (LevelType){.name = level->objects[at].type};
    }
    unsigned int answer =
        level_sorted(level, level->types, level->objects_count, EMBED_SIZEOF(LevelType), level_type_order);
    answer = (answer == REDDO2D_READ)
                 ? level_sorted(level, level->ids, level->objects_count, EMBED_SIZEOF(LevelId), level_id_order)
                 : answer;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < level->objects_count); at += 1u)
    {
        const int fresh = (level->types_count == 0u) ||
                          !level_same(level->types[level->types_count - 1u].name, level->types[at].name);
        level->types[level->types_count - (fresh ? 0u : 1u)] = level->types[at];
        level->types_count += fresh ? 1u : 0u;
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < level->objects_count); at += 1u)
    {
        LevelObject *const object = &level->objects[at];
        unsigned int low = 0u;
        unsigned int high = level->types_count;
        while ((low + 1u) < high)
        {
            const unsigned int middle = low + ((high - low) / 2u);
            const int before = level_words_order(level->types[middle].name, object->type) <= 0;
            low = before ? middle : low;
            high = before ? high : middle;
        }
        object->which = low;
        LevelType *const type = &level->types[low];
        // the first object of a type gives the size of its entity, and the sizes are below 2^28
        type->width =
            (type->width != 0u) ? type->width : ((object->width >= 1.0) ? (unsigned int)object->width : level->size);
        type->height = (type->height != 0u) ? type->height
                                            : ((object->height >= 1.0) ? (unsigned int)object->height : level->size);
    }
    for (unsigned int at = 0u; at < level->fields_count; at += 1u)
    {
        LevelField *const field = &level->fields[at];
        field->word = (StatementWord){names + field->name, field->length};
        field->owner = (field->object != REDDO2D_NONE) ? level->objects[field->object].which : REDDO2D_NONE;
    }
    answer = (answer == REDDO2D_READ)
                 ? level_sorted(level, level->fields, level->fields_count, EMBED_SIZEOF(LevelField), level_field_order)
                 : answer;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < level->fields_count); at += 1u)
    {
        LevelField *const field = &level->fields[at];
        const LevelField *const last = (at != 0u) ? &level->fields[at - 1u] : EMBED_NULL;
        const int fresh = (last == EMBED_NULL) || (last->owner != field->owner) || (last->kind != field->kind) ||
                          (last->tileset != field->tileset) || !level_same(last->word, field->word);
        if (fresh)
        {
            // the record keeps its name and its kind, as the next sort moves the fields
            level->definitions[level->definitions_count] = (LevelDefinition){
                .owner = field->owner, .kind = field->kind, .tileset = field->tileset, .word = field->word};
            level->definitions_count += 1u;
        }
        field->definition = level->definitions_count - 1u;
    }
    return (answer == REDDO2D_READ)
               ? level_sorted(level, level->fields, level->fields_count, EMBED_SIZEOF(LevelField), level_value_order)
               : answer;
}

// the cells of the tables at the counts of the first walk: REDDO2D_READ, or REDDO2D_NO_CELL
unsigned int level_cells_taken(Level *level)
{
    const CellOwner *const owner = level->args->owner;
    const embed_word tilesets = (embed_word)level->tilesets_count + 1u;
    const embed_word layers = (embed_word)level->layers_count + 1u;
    const embed_word objects = (embed_word)level->objects_count + 1u;
    const embed_word fields = (embed_word)level->fields_count + 1u;
    level->tilesets =
        (LevelTileset *)g_platform_guard->temporary_buf_alloc(tilesets * EMBED_SIZEOF(LevelTileset), owner);
    level->layers = (LevelLayer *)g_platform_guard->temporary_buf_alloc(layers * EMBED_SIZEOF(LevelLayer), owner);
    level->objects = (LevelObject *)g_platform_guard->temporary_buf_alloc(objects * EMBED_SIZEOF(LevelObject), owner);
    level->ids = (LevelId *)g_platform_guard->temporary_buf_alloc(objects * EMBED_SIZEOF(LevelId), owner);
    level->types = (LevelType *)g_platform_guard->temporary_buf_alloc(objects * EMBED_SIZEOF(LevelType), owner);
    level->fields = (LevelField *)g_platform_guard->temporary_buf_alloc(fields * EMBED_SIZEOF(LevelField), owner);
    level->definitions =
        (LevelDefinition *)g_platform_guard->temporary_buf_alloc(fields * EMBED_SIZEOF(LevelDefinition), owner);
    level->uses =
        (unsigned int *)g_platform_guard->temporary_buf_alloc((tilesets * layers) * EMBED_SIZEOF(unsigned int), owner);
    const int taken = (level->tilesets != EMBED_NULL) && (level->layers != EMBED_NULL) &&
                      (level->objects != EMBED_NULL) && (level->ids != EMBED_NULL) && (level->types != EMBED_NULL) &&
                      (level->fields != EMBED_NULL) && (level->definitions != EMBED_NULL) &&
                      (level->uses != EMBED_NULL);
    if (taken)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = level->uses, .val = 0,
                   .bytes = (tilesets * layers) * EMBED_SIZEOF(unsigned int));
    }
    return taken ? REDDO2D_READ : REDDO2D_NO_CELL;
}

void level_ended(Level *level)
{
    const CellOwner *const owner = level->args->owner;
    void *const cells[] = {level->uses, level->definitions, level->fields, level->types,
                           level->ids,  level->objects,     level->layers, level->tilesets};
    reddo2d_shadow_ended(&level->words);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(cells) / EMBED_SIZEOF(cells[0])); at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], owner);
        }
    }
    for (unsigned int left = level->sources_count; left > 1u; left -= 1u)
    {
        LevelSource *const source = &level->sources[left - 1u];
        // Explicit cast drops the const, as the cell of the path is that of this file
        void *const parts[] = {source->bytes, (void *)source->path.text};
        for (unsigned int at = 0u; at < 2u; at += 1u)
        {
            if (parts[at] != EMBED_NULL)
            {
                g_platform_guard->buf_release(parts[at], owner);
            }
        }
    }
    g_platform_guard->buf_release(level, owner);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_merge.c: the levels of a project of LDtk against their maps of Tiled (map_merge.h). Each change is a splice of
// the text of the project. The splices of all levels go into that text at the end, in the order of their places
#include "map_merge.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_merge_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "text/messages/messages.h"

void merge_noted(const Merge *merge, StatementWord name, const char *text)
{
    if (merge->args->notes_out == EMBED_NULL)
    {
        return;
    }
    VerbaLinea *const line = &merge->args->notes_out->line;
    const StatementWord level = convert_text(merge->convert, merge->level, MAP_WORD_NAME);
    (void)mmgr_line_put_n(line, level.text, level.length);
    mmgr_line_put(line, ": ");
    (void)mmgr_line_put_n(line, name.text, name.length);
    mmgr_line_put(line, (name.length != 0u) ? ": " : "");
    mmgr_line_put(line, command_line_message(text));
    mmgr_line_ch(line, '\n');
}

// the part `part` onto the parts of the edits
static void merge_part(Merge *merge, const MergePart *part)
{
    // Explicit cast reads the part as its bytes, which the end of the merge copies back into a part
    (void)mmgr_line_put_n(&merge->out->parts.line, (const char *)part, EMBED_SIZEOF(*part));
    merge->out->parts_count += 1u;
}

void merge_edit(Merge *merge, unsigned int node, unsigned int kind)
{
    const MergeEdit edit = {node, kind, merge->out->edits_count, merge->out->parts_count};
    // Explicit cast reads the edit as its bytes, as with a part
    (void)mmgr_line_put_n(&merge->out->edits.line, (const char *)&edit, EMBED_SIZEOF(edit));
    merge->out->edits_count += 1u;
}

void merge_edit_ended(Merge *merge)
{
    merge_part(merge, &(MergePart){.part = MERGE_DONE});
}

void merge_open(Merge *merge, unsigned int kind, StatementWord key)
{
    merge_part(merge, &(MergePart){.part = MERGE_OPEN, .kind = kind, .key = key});
}

void merge_close(Merge *merge)
{
    merge_part(merge, &(MergePart){.part = MERGE_CLOSE});
}

void merge_value(Merge *merge, unsigned int kind, StatementWord key, StatementWord text)
{
    merge_part(merge, &(MergePart){.part = MERGE_VALUE, .kind = kind, .key = key, .text = text});
}

void merge_copy(Merge *merge, unsigned int node)
{
    merge_part(merge, &(MergePart){.part = MERGE_COPY, .node = node});
}

VerbaLinea *merge_words(Merge *merge, unsigned int *at)
{
    VerbaLinea *const line = &merge->out->words.line;
    // the words are below REDDO2D_FILE_BYTES, the bound of their text
    *at = (unsigned int)statement_put_bytes(line);
    return line;
}

void merge_words_ended(Merge *merge, unsigned int kind, StatementWord key, unsigned int at)
{
    const unsigned int end = (unsigned int)statement_put_bytes(&merge->out->words.line);
    merge_part(merge,
               &(MergePart){
                   .part = MERGE_VALUE, .kind = kind, .at = at, .own = 1, .key = key, .text = {EMBED_NULL, end - at}});
}

void merge_number(Merge *merge, StatementWord key, double number)
{
    unsigned int at = 0u;
    VerbaLinea *const line = merge_words(merge, &at);
    mmgr_line_general(line, number, 15u, 0u, EMBED_FALSE);
    merge_words_ended(merge, JSON_VALUE, key, at);
}

void merge_pair(Merge *merge, StatementWord key, double one, double other)
{
    unsigned int at = 0u;
    VerbaLinea *const line = merge_words(merge, &at);
    mmgr_line_general(line, one, 15u, 0u, EMBED_FALSE);
    mmgr_line_ch(line, ',');
    mmgr_line_general(line, other, 15u, 0u, EMBED_FALSE);
    merge_words_ended(merge, JSON_NUMBERS, key, at);
}

const MergeEntry *merge_entry(const MergeEntry *entries, unsigned int count, unsigned int id)
{
    unsigned int low = 0u;
    unsigned int high = count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = entries[middle].id < id;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return ((low < count) && (entries[low].id == id)) ? &entries[low] : EMBED_NULL;
}

int merge_near(double one, double other)
{
    const double apart = (one > other) ? (one - other) : (other - one);
    const double size = (one < 0.0) ? -one : one;
    return apart <= ((0.00001 * size) + 0.000001);
}

const ConvertTileset *merge_tileset(const Merge *merge, embed_u32 gid)
{
    const embed_u32 bare = gid & REDDO2D_MAP_GID;
    const Convert *const convert = merge->convert;
    const ConvertTileset *found = EMBED_NULL;
    for (unsigned int at = 0u; at < convert->tilesets_count; at += 1u)
    {
        const ConvertTileset *const tileset = &convert->tilesets[at];
        found = ((bare >= tileset->first) && ((bare - tileset->first) < tileset->count)) ? tileset : found;
    }
    return found;
}

embed_u32 merge_gid(const Merge *merge, embed_u32 gid)
{
    const embed_u32 bare = gid & REDDO2D_MAP_GID;
    const MergeMap *const given = &merge->given;
    if (bare == 0u)
    {
        return 0u;
    }
    // a save of Tiled can give a tileset another first gid, and the name of the tileset stays
    unsigned int which = REDDO2D_NONE;
    for (unsigned int at = 0u; at < given->room.tilesets_count; at += 1u)
    {
        which = (bare >= given->room.tilesets[at].first) ? at : which;
    }
    if (which == REDDO2D_NONE)
    {
        return REDDO2D_NONE;
    }
    const StatementWord name = given->room.tilesets[which].name;
    const embed_u32 index = bare - given->room.tilesets[which].first;
    for (unsigned int at = 0u; at < merge->convert->tilesets_count; at += 1u)
    {
        const ConvertTileset *const tileset = &merge->convert->tilesets[at];
        const int is =
            ((tileset->values != 0u) == (given->values[which] != 0)) && (tileset->name.length == name.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = tileset->name.text, .other = name.text, .bytes = name.length) ==
             0);
        if (is)
        {
            return (index < tileset->count) ? ((tileset->first + index) | (gid & ~REDDO2D_MAP_GID)) : REDDO2D_NONE;
        }
    }
    return REDDO2D_NONE;
}

static int merge_entry_order(const void *left, const void *right)
{
    const unsigned int one = ((const MergeEntry *)left)->id;
    const unsigned int other = ((const MergeEntry *)right)->id;
    return (one > other) - (one < other);
}

// The walk over the statements of the map `map`. The first walk counts its layers and its objects, and with `write`
// they go into their cells. The answer is REDDO2D_READ, or a refusal of a statement
static unsigned int merge_walked(MergeMap *map, int write)
{
    RoomStatement statement;
    unsigned int next = 0u;
    unsigned int holder = REDDO2D_NONE;
    map->layers_count = 0u;
    map->objects_count = 0u;
    map->room.tilesets_count = 0u;
    while (next < map->cfg.length)
    {
        const unsigned int answer = room_statement(&map->room, next, &statement);
        next = statement.next;
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        // an id of Tiled is a count from 1
        const unsigned int id = (unsigned int)room_number(&statement, MAP_WORD_ID, 0.0);
        const int object = room_is(&statement, MAP_WORD_OBJECT);
        const int layer = room_is(&statement, MAP_WORD_LAYER) || room_is(&statement, MAP_WORD_IMAGELAYER) ||
                          (room_is(&statement, MAP_WORD_OBJECTGROUP) && (id != 0u));
        if (room_is(&statement, MAP_WORD_MAP))
        {
            map->infinite = statement_word_is(room_value(&statement, MAP_WORD_INFINITE), "1");
        }
        else if (room_is(&statement, MAP_WORD_TILESET) && (map->room.tilesets_count < MAP_CARRY_TILESETS))
        {
            const unsigned int at = map->room.tilesets_count;
            // the gids of a map are below 32 bits
            map->room.tilesets[at] = (RoomTileset){(unsigned int)room_number(&statement, MAP_WORD_FIRSTGID, 0.0),
                                                   room_value(&statement, MAP_WORD_NAME)};
            map->values[at] = statement_word_is(room_value(&statement, MAP_WORD_CLASS), map_word_at(MAP_WORD_VALUES));
            map->room.tilesets_count += 1u;
        }
        else if (layer)
        {
            holder = id;
            if (write)
            {
                map->layers[map->layers_count] = (MergeEntry){id, statement.at, REDDO2D_NONE};
            }
            map->layers_count += 1u;
        }
        else if (object && (holder != REDDO2D_NONE))
        {
            if (write)
            {
                map->objects[map->objects_count] = (MergeEntry){id, statement.at, holder};
            }
            map->objects_count += 1u;
        }
    }
    return REDDO2D_READ;
}

// The `length` bytes at `text`, a map text, into `map`. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_map_begun(MergeMap *map, const char *text, unsigned int length, const CellOwner *owner)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = map, .val = 0, .bytes = EMBED_SIZEOF(*map));
    map->cfg = (Reddo2dMapRoomCfg){.text = text, .length = length, .owner = owner};
    map->room.args = &map->cfg;
    unsigned int answer = merge_walked(map, 0);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const embed_word counts[2] = {(embed_word)map->layers_count + 1u, (embed_word)map->objects_count + 1u};
    map->layers = (MergeEntry *)g_platform_guard->temporary_buf_alloc(counts[0] * EMBED_SIZEOF(MergeEntry), owner);
    map->objects = (MergeEntry *)g_platform_guard->temporary_buf_alloc(counts[1] * EMBED_SIZEOF(MergeEntry), owner);
    const embed_word most = (counts[0] > counts[1]) ? counts[0] : counts[1];
    void *const scratch = g_platform_guard->temporary_buf_alloc(most * EMBED_SIZEOF(MergeEntry), owner);
    if ((map->layers == EMBED_NULL) || (map->objects == EMBED_NULL) || (scratch == EMBED_NULL))
    {
        answer = REDDO2D_NO_CELL;
    }
    else
    {
        answer = merge_walked(map, 1);
        (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = map->layers, .bytes = EMBED_SIZEOF(MergeEntry),
                         .scratch = scratch, .count = map->layers_count, .order = merge_entry_order);
        (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = map->objects, .bytes = EMBED_SIZEOF(MergeEntry),
                         .scratch = scratch, .count = map->objects_count, .order = merge_entry_order);
    }
    if (scratch != EMBED_NULL)
    {
        g_platform_guard->buf_release(scratch, owner);
    }
    return answer;
}

static void merge_map_ended(MergeMap *map, const CellOwner *owner)
{
    if (map->objects != EMBED_NULL)
    {
        g_platform_guard->buf_release(map->objects, owner);
    }
    if (map->layers != EMBED_NULL)
    {
        g_platform_guard->buf_release(map->layers, owner);
    }
}

// The keys of the layer of `trace` that changed. The definition of the layer has its name, its place and its
// opacity. The level has only `visible`
static void merge_layer_keys(Merge *merge, const ConvertTrace *trace, const RoomStatement *own,
                             const RoomStatement *given)
{
    const StatementWord name = room_value(own, MAP_WORD_NAME);
    const int moved =
        !merge_near(room_number(own, MAP_WORD_OFFSETX, 0.0), room_number(given, MAP_WORD_OFFSETX, 0.0)) ||
        !merge_near(room_number(own, MAP_WORD_OFFSETY, 0.0), room_number(given, MAP_WORD_OFFSETY, 0.0)) ||
        !merge_near(room_number(own, MAP_WORD_OPACITY, 1.0), room_number(given, MAP_WORD_OPACITY, 1.0)) ||
        !merge_near(room_number(own, MAP_WORD_PARALLAXX, 1.0), room_number(given, MAP_WORD_PARALLAXX, 1.0)) ||
        !merge_near(room_number(own, MAP_WORD_PARALLAXY, 1.0), room_number(given, MAP_WORD_PARALLAXY, 1.0));
    if (moved)
    {
        merge_noted(merge, name, "reddo2d.note.layer-definition");
    }
    const int hidden = statement_word_is(room_value(given, MAP_WORD_VISIBLE), "0");
    const int values = (trace->kind == CONVERT_VALUES) || (trace->kind == CONVERT_BACKGROUND);
    if (!values && (trace->part == 0u) && (hidden != statement_word_is(room_value(own, MAP_WORD_VISIBLE), "0")))
    {
        const unsigned int node = json_child(merge->convert->tree, trace->layer, map_word_at(MAP_WORD_VISIBLE));
        if (node == REDDO2D_NONE)
        {
            merge_noted(merge, name, "reddo2d.note.layer-on");
            return;
        }
        merge_edit(merge, node, MERGE_PLACE);
        merge_value(merge, JSON_VALUE, merge->convert->tree->nodes[node].key,
                    convert_word(statement_truth_word(!hidden)));
        merge_edit_ended(merge);
    }
}

// what the layer `id` of the first map is from, EMBED_NULL for none
static const ConvertTrace *merge_layer_trace(const Merge *merge, unsigned int id)
{
    const ConvertTrace *found = EMBED_NULL;
    for (unsigned int at = 0u; at < merge->trace_count; at += 1u)
    {
        const unsigned int kind = merge->trace[at].kind;
        const int layer = (kind <= CONVERT_ENTITIES) || (kind == CONVERT_BACKGROUND);
        found = (layer && (merge->trace[at].id == id)) ? &merge->trace[at] : found;
    }
    return found;
}

// The two maps of the level against each other. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_compared(Merge *merge)
{
    RoomStatement own;
    RoomStatement given;
    unsigned int answer = REDDO2D_READ;
    const StatementWord none = {"", 0u};
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < merge->trace_count); at += 1u)
    {
        const ConvertTrace *const trace = &merge->trace[at];
        const int layer = (trace->kind <= CONVERT_ENTITIES) || (trace->kind == CONVERT_BACKGROUND);
        if (!layer)
        {
            const MergeEntry *const one = merge_entry(merge->own.objects, merge->own.objects_count, trace->id);
            const MergeEntry *const other = merge_entry(merge->given.objects, merge->given.objects_count, trace->id);
            // a layer that Tiled removed keeps its objects
            const int there = (one != EMBED_NULL) &&
                              (merge_entry(merge->given.layers, merge->given.layers_count, one->holder) != EMBED_NULL);
            if (there && (trace->kind == CONVERT_ENTITY))
            {
                merge_entity(merge, trace, one, other);
            }
            else if (there && (trace->kind == CONVERT_TILE))
            {
                merge_tile_object(merge, trace, one, other);
            }
            continue;
        }
        const MergeEntry *const one = merge_entry(merge->own.layers, merge->own.layers_count, trace->id);
        const MergeEntry *const other = merge_entry(merge->given.layers, merge->given.layers_count, trace->id);
        answer = (one != EMBED_NULL) ? room_statement(&merge->own.room, one->at, &own) : REDDO2D_UNKNOWN;
        if ((answer == REDDO2D_READ) && (other == EMBED_NULL))
        {
            merge_noted(merge, room_value(&own, MAP_WORD_NAME), "reddo2d.note.layer-stays");
            continue;
        }
        answer = (answer == REDDO2D_READ) ? room_statement(&merge->given.room, other->at, &given) : answer;
        if (answer == REDDO2D_READ)
        {
            merge_layer_keys(merge, trace, &own, &given);
        }
        if ((answer == REDDO2D_READ) && room_is(&own, MAP_WORD_LAYER) && room_is(&given, MAP_WORD_LAYER))
        {
            answer = merge_cells(merge, trace, one, other);
        }
        else if ((answer == REDDO2D_READ) && (trace->kind == CONVERT_VALUES) && room_is(&given, MAP_WORD_OBJECTGROUP))
        {
            answer = merge_value_objects(merge, trace, other);
        }
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < merge->given.objects_count); at += 1u)
    {
        const MergeEntry *const entry = &merge->given.objects[at];
        if (merge_entry(merge->own.objects, merge->own.objects_count, entry->id) != EMBED_NULL)
        {
            continue;
        }
        const ConvertTrace *const trace = merge_layer_trace(merge, entry->holder);
        if ((trace != EMBED_NULL) && (trace->kind == CONVERT_ENTITIES))
        {
            merge_entity_new(merge, trace, entry);
        }
        else if ((trace != EMBED_NULL) && (trace->kind == CONVERT_LOOSE))
        {
            merge_tile_new(merge, trace, entry);
        }
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < merge->given.layers_count); at += 1u)
    {
        const MergeEntry *const entry = &merge->given.layers[at];
        if ((merge_layer_trace(merge, entry->id) == EMBED_NULL) &&
            (room_statement(&merge->given.room, entry->at, &given) == REDDO2D_READ))
        {
            merge_noted(merge, room_value(&given, MAP_WORD_NAME), "reddo2d.note.layer-unknown");
        }
    }
    // the size and the color of the level are on the first statement of a map
    answer = (answer == REDDO2D_READ) ? room_statement(&merge->own.room, 0u, &own) : answer;
    answer = (answer == REDDO2D_READ) ? room_statement(&merge->given.room, 0u, &given) : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((room_number(&own, MAP_WORD_WIDTH, 0.0) != room_number(&given, MAP_WORD_WIDTH, 0.0)) ||
        (room_number(&own, MAP_WORD_HEIGHT, 0.0) != room_number(&given, MAP_WORD_HEIGHT, 0.0)))
    {
        merge_noted(merge, none, "reddo2d.note.level-keeps-size");
    }
    const StatementWord color = room_value(&given, MAP_WORD_BACKGROUNDCOLOR);
    if (room_color(color, -1.0) != room_color(room_value(&own, MAP_WORD_BACKGROUNDCOLOR), -1.0))
    {
        // the last six digits are the color, as Tiled can write its alpha before them
        const unsigned int skip = (color.length > 6u) ? (color.length - 6u) : 0u;
        const StatementWords *const keys = map_words(MAP_WORDS_LEVEL_COLOR);
        for (unsigned int at = 0u; at < keys->count; at += 1u)
        {
            const unsigned int node = json_child(merge->convert->tree, merge->level, keys->words[at]);
            if (node != REDDO2D_NONE)
            {
                unsigned int begun = 0u;
                merge_edit(merge, node, MERGE_PLACE);
                VerbaLinea *const line = merge_words(merge, &begun);
                mmgr_line_ch(line, '#');
                (void)mmgr_line_put_n(line, color.text + skip, color.length - skip);
                merge_words_ended(merge, JSON_STRING, merge->convert->tree->nodes[node].key, begun);
                merge_edit_ended(merge);
            }
        }
    }
    merge_level_fields(merge);
    return REDDO2D_READ;
}

// The level of `merge` as the map that its conversion makes, with what each part of it is from. `made` takes the text.
// The answer is REDDO2D_READ, or a refusal
static unsigned int merge_made(Merge *merge, PlatformText *made)
{
    Convert *const convert = merge->convert;
    const Convert begun = *convert;
    PlatformText counted;
    // the first conversion counts the parts
    platform_text_begun(&counted, REDDO2D_FILE_BYTES, platform_owner_place(merge->args->owner), PLATFORM_TIER_MOVABLE);
    convert->out = &counted.line;
    unsigned int answer = convert_level_put(convert, merge->level);
    platform_text_ended(&counted);
    merge->trace_count = convert->trace_count;
    *convert = begun;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    merge->trace = (ConvertTrace *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)merge->trace_count + 1u) * EMBED_SIZEOF(ConvertTrace), merge->args->owner);
    if (merge->trace == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    convert->trace = merge->trace;
    convert->trace_room = merge->trace_count;
    convert->out = &made->line;
    return convert_level_put(convert, merge->level);
}

// The level at `level` of the conversion `convert` against the `length` bytes at `text`, its map that comes back. The
// changes go into `out`. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_level(const Reddo2dMapMergeCfg *args, const Convert *convert, unsigned int level,
                                MergeTree *out, StatementWord text)
{
    PlatformText made;
    Merge merge;
    Convert own = *convert;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &merge, .val = 0, .bytes = EMBED_SIZEOF(merge));
    merge.args = args;
    merge.out = out;
    merge.convert = &own;
    merge.level = level;
    platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = merge_made(&merge, &made);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&made) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    // the map is below REDDO2D_FILE_BYTES, its bound
    answer = (answer == REDDO2D_READ)
                 ? merge_map_begun(&merge.own, bytes, (unsigned int)platform_text_size(&made), args->owner)
                 : answer;
    answer = (answer == REDDO2D_READ) ? merge_map_begun(&merge.given, text.text, text.length, args->owner) : answer;
    if ((answer == REDDO2D_READ) && merge.given.infinite)
    {
        const StatementWord none = {"", 0u};
        merge_noted(&merge, none, "reddo2d.note.level-infinite");
    }
    else
    {
        answer = (answer == REDDO2D_READ) ? merge_compared(&merge) : answer;
    }
    merge_map_ended(&merge.given, args->owner);
    merge_map_ended(&merge.own, args->owner);
    if (merge.trace != EMBED_NULL)
    {
        g_platform_guard->buf_release(merge.trace, args->owner);
    }
    platform_text_ended(&made);
    return answer;
}

static int merge_edit_order(const void *left, const void *right)
{
    const MergeEdit *const one = (const MergeEdit *)left;
    const MergeEdit *const other = (const MergeEdit *)right;
    const int node = (one->node > other->node) - (one->node < other->node);
    const int kind = (one->kind > other->kind) - (one->kind < other->kind);
    const int order = (one->order > other->order) - (one->order < other->order);
    return (node != 0) ? node : ((kind != 0) ? kind : order);
}

static void merge_tree_begun(MergeTree *out, const CellOwner *owner)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = out, .val = 0, .bytes = EMBED_SIZEOF(*out));
    platform_text_begun(&out->edits, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&out->parts, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&out->words, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
}

static void merge_tree_ended(MergeTree *out)
{
    platform_text_ended(&out->words);
    platform_text_ended(&out->parts);
    platform_text_ended(&out->edits);
}

// The work on the new tree: the first tree, and its edits in the order of their nodes with the place of the next one.
// Then come their parts, their words, and the tree that takes the nodes
typedef struct
{
    const JsonTree *from;
    const MergeEdit *edits;
    unsigned int edits_count;
    unsigned int next;
    const MergePart *parts;
    const char *words;
    JsonTree *out;
} MergeMake;

// the node `node` of the first tree with what is in it, and no edit
static void merge_raw_put(MergeMake *make, unsigned int node)
{
    const JsonNode *const nodes = make->from->nodes;
    const unsigned int at = json_node_put(make->out, nodes[node].kind, nodes[node].key, nodes[node].text);
    for (unsigned int child = node + 1u; child < nodes[node].next; child = nodes[child].next)
    {
        merge_raw_put(make, child);
    }
    json_node_ended(make->out, at, nodes[node].count);
}

// The parts from `at` on up to the end of their object or of their edit, with the place after it into `at`. The answer
// is the count of the nodes
static unsigned int merge_parts_put(MergeMake *make, unsigned int *at)
{
    unsigned int count = 0u;
    for (;;)
    {
        const MergePart *const part = &make->parts[*at];
        *at += 1u;
        if ((part->part == MERGE_CLOSE) || (part->part == MERGE_DONE))
        {
            return count;
        }
        count += 1u;
        if (part->part == MERGE_COPY)
        {
            merge_raw_put(make, part->node);
            continue;
        }
        const StatementWord text = part->own ? (StatementWord){make->words + part->at, part->text.length} : part->text;
        const unsigned int node = json_node_put(make->out, part->kind, part->key, text);
        if (part->part == MERGE_OPEN)
        {
            const unsigned int inside = merge_parts_put(make, at);
            json_node_ended(make->out, node, inside);
        }
    }
}

// the node `node` of the first tree with its edits. The answer is the count of the nodes that take its place
static unsigned int merge_node_put(MergeMake *make, unsigned int node)
{
    const JsonNode *const nodes = make->from->nodes;
    // a node that goes takes the edits inside it along
    while ((make->next < make->edits_count) && (make->edits[make->next].node < node))
    {
        make->next += 1u;
    }
    const unsigned int first = make->next;
    while ((make->next < make->edits_count) && (make->edits[make->next].node == node))
    {
        make->next += 1u;
    }
    const unsigned int past = make->next;
    if ((past > first) && (make->edits[past - 1u].kind == MERGE_PLACE))
    {
        unsigned int at = make->edits[past - 1u].first;
        return merge_parts_put(make, &at);
    }
    const unsigned int own = json_node_put(make->out, nodes[node].kind, nodes[node].key, nodes[node].text);
    unsigned int count = 0u;
    for (unsigned int child = node + 1u; child < nodes[node].next; child = nodes[child].next)
    {
        count += merge_node_put(make, child);
    }
    for (unsigned int each = first; each < past; each += 1u)
    {
        unsigned int at = make->edits[each].first;
        count += merge_parts_put(make, &at);
    }
    json_node_ended(make->out, own, count);
    return 1u;
}

// The file of the tree of `built` with the edits of `out` onto `file`. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_file_put(MergeTree *out, const JsonBuilt *built, PlatformText *file, const CellOwner *owner)
{
    if (out->edits_count == 0u)
    {
        return json_file_put(&built->form, &built->tree, built->blanks, file);
    }
    const char *const words = platform_text_bytes(&out->words);
    const embed_word edits_size = (embed_word)out->edits_count * EMBED_SIZEOF(MergeEdit);
    const embed_word parts_size = (embed_word)out->parts_count * EMBED_SIZEOF(MergePart);
    MergeEdit *const edits = (MergeEdit *)g_platform_guard->temporary_buf_alloc(edits_size, owner);
    void *const scratch = g_platform_guard->temporary_buf_alloc(edits_size, owner);
    MergePart *const parts = (MergePart *)g_platform_guard->temporary_buf_alloc(parts_size, owner);
    JsonNode *nodes = EMBED_NULL;
    unsigned int answer = REDDO2D_NO_CELL;
    if ((words != EMBED_NULL) && (edits != EMBED_NULL) && (scratch != EMBED_NULL) && (parts != EMBED_NULL) &&
        platform_text_read(&out->edits, 0ULL, (char *)edits, edits_size) &&
        platform_text_read(&out->parts, 0ULL, (char *)parts, parts_size))
    {
        (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = edits, .bytes = EMBED_SIZEOF(MergeEdit), .scratch = scratch,
                         .count = out->edits_count, .order = merge_edit_order);
        // the first run counts the nodes, and the second one fills their cell
        JsonTree tree = built->tree;
        tree.nodes = EMBED_NULL;
        tree.count = 0u;
        MergeMake make = {.from = &built->tree,
                          .edits = edits,
                          .edits_count = out->edits_count,
                          .parts = parts,
                          .words = words,
                          .out = &tree};
        (void)merge_node_put(&make, 0u);
        nodes =
            (JsonNode *)g_platform_guard->temporary_buf_alloc((embed_word)tree.count * EMBED_SIZEOF(JsonNode), owner);
        if (nodes != EMBED_NULL)
        {
            tree.nodes = nodes;
            tree.room = tree.count;
            tree.count = 0u;
            make.next = 0u;
            (void)merge_node_put(&make, 0u);
            json_tree_ruled(&tree, &built->rules);
            answer = json_file_put(&built->form, &tree, built->blanks, file);
        }
    }
    void *const cells[] = {nodes, parts, scratch, edits};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(cells) / EMBED_SIZEOF(cells[0])); at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], owner);
        }
    }
    return answer;
}

// The level at `level`, whose layers are in a file of its own, against its map. The file goes to the caller with its
// changes, whose count goes onto `changes`. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_apart(const Reddo2dMapMergeCfg *args, const Convert *convert, unsigned int level,
                                StatementWord text, unsigned int *changes)
{
    char path[REDDO2D_MAP_PATH_BYTES];
    ConvertFile file;
    MergeTree out;
    PlatformText whole;
    const StatementWord source = convert_text(convert, level, MAP_WORD_EXTERNAL_REL_PATH);
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    (void)mmgr_line_put_n(&line, source.text, source.length);
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    if (!convert_file_loaded(convert, path, REDDO2D_JSON_LDTK, &file))
    {
        convert_file_ended(convert, &file);
        return REDDO2D_UNKNOWN;
    }
    Reddo2dMapConvertCfg cfg = *convert->args;
    cfg.text = platform_text_bytes(&file.text);
    // the text is below REDDO2D_FILE_BYTES, its bound
    cfg.length = (unsigned int)platform_text_size(&file.text);
    Convert own = *convert;
    own.args = &cfg;
    own.tree = &file.built.tree;
    own.rules = &file.built.rules;
    own.defs = convert;
    merge_tree_begun(&out, args->owner);
    platform_text_begun(&whole, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = (text.length != 0u) ? merge_level(args, &own, 0u, &out, text) : REDDO2D_READ;
    answer = (answer == REDDO2D_READ) ? merge_file_put(&out, &file.built, &whole, args->owner) : answer;
    const char *const result = (answer == REDDO2D_READ) ? platform_text_bytes(&whole) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (result == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    const int given = (answer != REDDO2D_READ) || (args->level == EMBED_NULL) ||
                      args->level(args->context, path, result, (unsigned int)platform_text_size(&whole));
    *changes += out.edits_count;
    platform_text_ended(&whole);
    merge_tree_ended(&out);
    convert_file_ended(convert, &file);
    return given ? answer : REDDO2D_UNWRITTEN;
}

// Each level of the project against its map. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_levels(const Reddo2dMapMergeCfg *args, const Convert *convert, MergeTree *out,
                                 unsigned int *changes)
{
    unsigned int count = 1u;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int which = 0u; (answer == REDDO2D_READ) && (which < count); which += 1u)
    {
        char name[REDDO2D_CHAIN_BYTES];
        char *bytes = EMBED_NULL;
        embed_word size = 0u;
        const unsigned int level = convert_found(convert, which, &count);
        if (level == REDDO2D_NONE)
        {
            break;
        }
        const StatementWord own = convert_text(convert, level, MAP_WORD_NAME);
        VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
        (void)mmgr_line_put_n(&line, own.text, own.length);
        const int named = mmgr_line_finish(&line) != 0u;
        const int found = (named && (args->map != EMBED_NULL)) ? args->map(args->context, name, &bytes, &size) : 0;
        if (found < 0)
        {
            return REDDO2D_UNREAD;
        }
        const int given = found != 0;
        // the caller gives a map below REDDO2D_FILE_BYTES
        const StatementWord text = {given ? bytes : "", given ? (unsigned int)size : 0u};
        const unsigned int list = convert_member(convert, level, MAP_WORD_LAYERS);
        const int listed = (list != REDDO2D_NONE) && (convert->tree->nodes[list].kind == JSON_LIST);
        if (!listed && (convert_text(convert, level, MAP_WORD_EXTERNAL_REL_PATH).length != 0u))
        {
            answer = merge_apart(args, convert, level, text, changes);
        }
        else if (given)
        {
            answer = merge_level(args, convert, level, out, text);
        }
        if (bytes != EMBED_NULL)
        {
            g_platform_guard->buf_release(bytes, args->owner);
        }
    }
    return answer;
}

unsigned int reddo2d_map_merged(const Reddo2dMapMergeCfg *args)
{
    JsonBuilt built;
    unsigned int root = 0u;
    const Reddo2dMapConvertCfg cfg = {.file = args->file,
                                      .context = args->context,
                                      .values = "",
                                      .text = args->text,
                                      .length = args->length,
                                      .owner = args->owner};
    *args->line_out = 0u;
    *args->changes_out = 0u;
    if (convert_program(&cfg) != REDDO2D_JSON_LDTK)
    {
        return REDDO2D_UNKNOWN;
    }
    const Reddo2dJsonTextCfg json = {.text = args->text,
                                     .length = args->length,
                                     .program = REDDO2D_JSON_LDTK,
                                     .owner = args->owner,
                                     .root_out = &root,
                                     .line_out = args->line_out};
    unsigned int answer = json_text_built(&json, &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    Convert convert;
    MergeTree out;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &convert, .val = 0, .bytes = EMBED_SIZEOF(convert));
    convert.args = &cfg;
    convert.tree = &built.tree;
    convert.rules = &built.rules;
    convert.layer = 1u;
    convert.object = 1u;
    convert.carried = 1;
    merge_tree_begun(&out, args->owner);
    unsigned int changes = 0u;
    answer = convert_words_begun(&convert);
    answer = (answer == REDDO2D_READ) ? merge_levels(args, &convert, &out, &changes) : answer;
    convert_words_ended(&convert);
    answer = (answer == REDDO2D_READ) ? merge_file_put(&out, &built, args->text_out, args->owner) : answer;
    *args->changes_out = out.edits_count + changes;
    merge_tree_ended(&out);
    json_text_built_ended(&built, args->owner);
    return answer;
}

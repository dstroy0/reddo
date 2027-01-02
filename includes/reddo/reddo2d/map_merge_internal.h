// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_merge_internal.h: what the parts of the merge of maps into a project share (map_merge.h). The levels and the
// edits are in map_merge.c. The tiles and the values are in map_merge_tile.c, and the entities and their fields in
// map_merge_entity.c
#ifndef REDDO2D_MAP_MERGE_INTERNAL_H
#define REDDO2D_MAP_MERGE_INTERNAL_H
#include "map_convert_internal.h"
#include "map_merge.h"
#include "map_room_internal.h"

// A layer or an object of a map: its id, the place of its line, and the id of the layer that holds an object
typedef struct
{
    unsigned int id;
    unsigned int at;
    unsigned int holder;
} MergeEntry;

// A map with its layers and its objects, each in the order of their ids. `room` reads its statements (map_room.c), and
// it has the tilesets. `values` is 1 for a tileset with the colors of values
typedef struct
{
    Reddo2dMapRoomCfg cfg;
    Room room;
    int values[MAP_CARRY_TILESETS];
    MergeEntry *layers;
    unsigned int layers_count;
    MergeEntry *objects;
    unsigned int objects_count;
    int infinite;
} MergeMap;

// An edit of a node of the tree: the parts from `first` on, up to the part MERGE_DONE, take the place of the node. With
// MERGE_NEW they are the last nodes in the list or in the object at that node. `order` is the number of the edit
#define MERGE_NEW 0u
#define MERGE_PLACE 1u
typedef struct
{
    unsigned int node;
    unsigned int kind;
    unsigned int order;
    unsigned int first;
} MergeEdit;

// A part of an edit. It is a value of the kind `kind` (json_text_internal.h), the start of an object or of a list, or
// its end. It can also be a copy of the node `node` with what is in it, or the end of the edit. A text of the edit
// itself is the `text.length` bytes at `at` of the words, and `own` is 1 for it
#define MERGE_OPEN 0u
#define MERGE_CLOSE 1u
#define MERGE_VALUE 2u
#define MERGE_COPY 3u
#define MERGE_DONE 4u
typedef struct
{
    unsigned int part;
    unsigned int kind;
    unsigned int node;
    unsigned int at;
    int own;
    StatementWord key;
    StatementWord text;
} MergePart;

// The edits of one tree: their records and their parts as bytes, the words of the parts, and the count of each
typedef struct
{
    Reddo2dShadow edits;
    Reddo2dShadow parts;
    Reddo2dShadow words;
    unsigned int edits_count;
    unsigned int parts_count;
} MergeTree;

// The merge of one level: its caller, the edits of the tree that it is in, its conversion and its node. Then come the
// map that the conversion makes and the map that comes back. The trace says what each part of the first one is from
typedef struct
{
    const Reddo2dMapMergeCfg *args;
    MergeTree *out;
    Convert *convert;
    unsigned int level;
    MergeMap own;
    MergeMap given;
    ConvertTrace *trace;
    unsigned int trace_count;
} Merge;

// a note of the level of `merge`, with the name of the thing `name` where that is not empty
void merge_noted(const Merge *merge, StatementWord name, const char *text);
// An edit of the node `node` begins, MERGE_NEW or MERGE_PLACE. Its parts follow, up to merge_edit_ended
void merge_edit(Merge *merge, unsigned int node, unsigned int kind);
void merge_edit_ended(Merge *merge);
// An object or a list of the name `key`, up to merge_close
void merge_open(Merge *merge, unsigned int kind, StatementWord key);
void merge_close(Merge *merge);
// The word `text` as the value of the name `key`. The text stays as long as the tree does
void merge_value(Merge *merge, unsigned int kind, StatementWord key, StatementWord text);
// The words of a value begin at `at`, and the answer is the line that takes them. merge_words_ended makes the value of
// them
VerbaLinea *merge_words(Merge *merge, unsigned int *at);
void merge_words_ended(Merge *merge, unsigned int kind, StatementWord key, unsigned int at);
// the number `number` as the value of the name `key`
void merge_number(Merge *merge, StatementWord key, double number);
// the numbers `one` and `other` as the list of the name `key`
void merge_pair(Merge *merge, StatementWord key, double one, double other);
// the node `node` with what is in it
void merge_copy(Merge *merge, unsigned int node);
// The entry of the id `id` among the `count` entries at `entries`, EMBED_NULL for none
const MergeEntry *merge_entry(const MergeEntry *entries, unsigned int count, unsigned int id);
// Whether the numbers `one` and `other` are the same with the six digits that a save of Tiled keeps
int merge_near(double one, double other);
// The gid `gid` of the map that comes back as that of the first map. REDDO2D_NONE is a tile of a tileset that the
// project does not have
embed_u32 merge_gid(const Merge *merge, embed_u32 gid);
// the tileset of the first map that has the gid `gid`, EMBED_NULL for none
const ConvertTileset *merge_tileset(const Merge *merge, embed_u32 gid);

// The tiles or the values of the layer of `trace` that changed. The answer is REDDO2D_READ, or a refusal
unsigned int merge_cells(Merge *merge, const ConvertTrace *trace, const MergeEntry *own, const MergeEntry *given);
// The tile of the object of `trace` that changed. `given` is EMBED_NULL where the map has it no more
void merge_tile_object(Merge *merge, const ConvertTrace *trace, const MergeEntry *own, const MergeEntry *given);
// the object `given` as a new tile of the layer of `trace`
void merge_tile_new(Merge *merge, const ConvertTrace *trace, const MergeEntry *given);
// The values of the layer of `trace`, which are objects of the group `given` of the map. The answer is REDDO2D_READ, or
// REDDO2D_NO_CELL
unsigned int merge_value_objects(Merge *merge, const ConvertTrace *trace, const MergeEntry *given);

// The entity of `trace` that changed. `given` is EMBED_NULL where the map has it no more
void merge_entity(Merge *merge, const ConvertTrace *trace, const MergeEntry *own, const MergeEntry *given);
// the object `given` as a new entity of the layer of `trace`
void merge_entity_new(Merge *merge, const ConvertTrace *trace, const MergeEntry *given);
// the fields of the level by the properties of the two maps
void merge_level_fields(Merge *merge);

#endif

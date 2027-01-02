// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level_internal.h: what the parts of a new project of LDtk share (map_level.h).
//
// map_level.c reads the map into the tables here. map_level_table.c makes the definitions from them, and
// map_level_put.c writes the project
#ifndef REDDO2D_MAP_LEVEL_INTERNAL_H
#define REDDO2D_MAP_LEVEL_INTERNAL_H
#include "map_level.h"
#include "map_room_internal.h"
#include "rules_template.h"

// the files that a map names at most, and the bodies inside each other
#define LEVEL_SOURCES 64u
#define LEVEL_DEPTH 64u

// the kinds of a field
#define LEVEL_INT 0u
#define LEVEL_FLOAT 1u
#define LEVEL_BOOL 2u
#define LEVEL_COLOR 3u
#define LEVEL_STRING 4u
#define LEVEL_PATH 5u
#define LEVEL_REFERENCE 6u
#define LEVEL_TILE 7u

// A text of the map: the map itself is the first one, and then the files that it names. `path` is empty for the map
typedef struct
{
    Reddo2dMapRoomCfg cfg;
    StatementWord path;
    char *bytes;
} LevelSource;

// A tileset, or one image of a tileset of images. `columns` are those of Tiled, and `wide` those of LDtk, which counts
// a part of a tile too. `folder` is the path of the file that names the image, as the image goes from there. `at` is
// the place of its statement in the text `source`
typedef struct
{
    unsigned int first;
    unsigned int count;
    unsigned int columns;
    unsigned int wide;
    unsigned int down;
    unsigned int size;
    unsigned int spacing;
    unsigned int margin;
    unsigned int width;
    unsigned int height;
    unsigned int uid;
    unsigned int source;
    unsigned int at;
    int single;
    StatementWord name;
    StatementWord image;
    StatementWord folder;
} LevelTileset;

// A layer with what the groups around it give. `objects` is 1 for one of entities. An image layer is one too, with one
// entity. `uid` is that of a layer of entities, as a layer of tiles has one for each tileset
typedef struct
{
    unsigned int at;
    unsigned int columns;
    unsigned int uid;
    int objects;
    int visible;
    StatementWord name;
    double x;
    double y;
    double opacity;
    double across;
    double down;
} LevelLayer;

// An object: its layer, its id, and its place with the top left corner. `type` is the word for its entity, and `which`
// the place of that in the types
typedef struct
{
    unsigned int layer;
    unsigned int id;
    unsigned int which;
    StatementWord type;
    double x;
    double y;
    double width;
    double height;
} LevelObject;

// A field: its object, REDDO2D_NONE for one of the level, and its name as a part of the names, which `word` has after
// the read. The value is a word of
// the map, or a number where `numbered` is 1. A tile has its gid as the number. `definition` is its place in the
// definitions
typedef struct
{
    unsigned int object;
    unsigned int owner;
    unsigned int name;
    unsigned int length;
    unsigned int kind;
    unsigned int tileset;
    unsigned int definition;
    unsigned int each;
    int numbered;
    double number;
    StatementWord value;
    StatementWord word;
} LevelField;

// The definition of an entity, and that of a field with its name, its kind and its tileset. `owner` is the place of its
// entity, REDDO2D_NONE for the level
typedef struct
{
    StatementWord name;
    unsigned int uid;
    unsigned int width;
    unsigned int height;
} LevelType;
typedef struct
{
    unsigned int owner;
    unsigned int kind;
    unsigned int tileset;
    unsigned int uid;
    StatementWord word;
} LevelDefinition;

// an id of an object, and the place of the object
typedef struct
{
    unsigned int id;
    unsigned int object;
} LevelId;

// A new project: its caller, its output, and the tables. `spare` takes a field of the first walk. `reader` reads the
// text that level_room gives it. `uses` has the count of the tiles of each tileset on each layer, and then the uid of
// the layer of the project for the two. `others` counts the tilesets that a template alone names. `lost` counts the
// tiles of a layer that have no tileset, those outside of the map, and those with a turn
typedef struct
{
    const Reddo2dMapLevelCfg *args;
    VerbaLinea *out;
    // the templates of the project, while they go out
    const RulesTemplates *made;
    Room reader;
    LevelSource sources[LEVEL_SOURCES];
    unsigned int sources_count;
    Reddo2dShadow words;
    LevelTileset *tilesets;
    unsigned int tilesets_count;
    LevelLayer *layers;
    unsigned int layers_count;
    LevelObject *objects;
    LevelId *ids;
    unsigned int objects_count;
    LevelField *fields;
    LevelField spare;

    unsigned int fields_count;
    LevelType *types;
    unsigned int types_count;
    LevelDefinition *definitions;
    unsigned int definitions_count;
    unsigned int *uses;
    unsigned int columns;
    unsigned int rows;
    unsigned int size;
    unsigned int uid;
    unsigned int at;
    unsigned int others;
    unsigned int lost[3];
    int write;
    StatementWord color;
    // each ancestor of a layer in the walk, and the start of the name of a property at each depth
    LevelLayer groups[LEVEL_DEPTH];
    char prefix[LEVEL_DEPTH][REDDO2D_CHAIN_BYTES];
    char path[REDDO2D_CHAIN_BYTES];
} Level;

// the reader of the text `source` of the project
const Room *level_room(Level *level, unsigned int source);
// whether the two words have the same bytes
int level_same(StatementWord one, StatementWord other);
// The cells of the tables at the counts of the first walk. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
unsigned int level_cells_taken(Level *level);
// The entities and the definitions of the fields from the objects and the fields. The answer is REDDO2D_READ, or
// REDDO2D_NO_CELL
unsigned int level_defined(Level *level);
// the end of the project with its cells and its texts
void level_ended(Level *level);
// a note of the place that the read of the map is at
void level_noted(const Level *level, const char *text);
// the tileset that has the gid `gid` with no flips, EMBED_NULL for none
const LevelTileset *level_tileset(const Level *level, embed_u32 gid);
// The tile of `tileset` with the gid `gid` as LDtk counts it, with its place in the image
unsigned int level_tile(const LevelTileset *tileset, embed_u32 gid, unsigned int *x, unsigned int *y);

// What takes the tiles of a layer in the order of their cells. `gid` has the flips
typedef void (*LevelTileTaken)(Level *level, unsigned int layer, unsigned int column, unsigned int row, embed_u32 gid,
                               unsigned int which);
// Each tile of the layer `layer` to `taken` with `which`. The answer is REDDO2D_READ, or REDDO2D_NUMBER
unsigned int level_tiles(Level *level, unsigned int layer, LevelTileTaken taken, unsigned int which);

// the project of the tables onto its output. The answer is REDDO2D_READ, or a refusal
unsigned int level_project_put(Level *level);

#endif

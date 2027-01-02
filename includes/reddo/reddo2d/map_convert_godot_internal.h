// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_godot_internal.h: what the parts of the conversion of the tile maps of a scene of Godot share. The scene
// gives the layers and their cells (map_convert_godot_scene.c). The tile sets give the tiles (map_convert_godot_set.c).
// The image of the tiles and the map text come from both (map_convert_godot.c)
#ifndef REDDO2D_MAP_CONVERT_GODOT_INTERNAL_H
#define REDDO2D_MAP_CONVERT_GODOT_INTERNAL_H
#include "atlas_convert_internal.h"
#include "map.h"

// the bytes of a path at most, its end among them
#define GRID_PATH 512u
// The bounds of a scene. They are the layers of a map, the tile sets, the sources of a tile set, the images, and the
// frames of a tile
#define GRID_LAYERS REDDO2D_MAP_LAYERS
#define GRID_SETS 32u
#define GRID_SOURCES 2048u
#define GRID_IMAGES 1024u
#define GRID_FRAMES 64u

// The turns of a tile, in the bits of an alternative tile of Godot 4. The other bits are the number of that tile
#define GRID_FLIP_ACROSS 0x1000u
#define GRID_FLIP_DOWN 0x2000u
#define GRID_TRANSPOSE 0x4000u
#define GRID_TURNS (GRID_FLIP_ACROSS | GRID_FLIP_DOWN | GRID_TRANSPOSE)

// the forms of a grid, in the numbers of `TileSet.TileShape` of Godot 4
#define GRID_SQUARE 0u
#define GRID_ISOMETRIC 1u
#define GRID_HALF_OFFSET 2u
#define GRID_HEXAGON 3u

// The flags of a tile past those of its custom data: a shape that stops, one that fills the cell, and one from one side
#define GRID_FLAG_SHAPE 0x20000000u
#define GRID_FLAG_WHOLE 0x40000000u
#define GRID_FLAG_ONE_WAY 0x80000000u
// the names of custom data that a tile set gives as flags
#define GRID_NAMES 24u

// Where a node stands: its place and its scale, its color, its height, whether it shows, and whether it has a turn
typedef struct
{
    double at[2];
    double scale[2];
    double color[4];
    double height;
    unsigned int shows;
    unsigned int turned;
} GridPlace;

// A grid: its form, its layout and its axis in the numbers of Godot 4, and the sides of a cell in pixels of the map
typedef struct
{
    unsigned int form;
    unsigned int layout;
    unsigned int axis;
    double cell[2];
} GridForm;

// A tile set with the scale of the layers that have it. `external` is 1 for one of a file, and `id` names it. The names
// of its custom data are the names of flags. `centered` is 1 for the layers of Godot 3 with their textures in the
// middle of the cells
typedef struct
{
    StatementWord id;
    unsigned int external;
    double scale[2];
    GridForm form;
    char names[GRID_NAMES][REDDO2D_CHAIN_BYTES];
    unsigned int read;
    unsigned int centered;
} GridSet;

// A layer: its name, its place, its tile set, and its cells among those of the map. `old` is 1 for a node of Godot 3,
// which has the grid itself in `form`. `format` tells how its data hold a cell, and
// `centered` whether the textures go to the middle of the cells
typedef struct
{
    StatementWord name;
    GridPlace place;
    unsigned int set;
    unsigned int old;
    unsigned int format;
    unsigned int order;
    unsigned int centered;
    GridForm form;
    unsigned int first;
    unsigned int count;
} GridLayer;

// A cell: its place in Godot, and the tile that it shows. `tile` is the place of that tile in the table
typedef struct
{
    int x;
    int y;
    unsigned int tile;
} GridCell;

// What names a tile: its set, its source, its place in the source, and its alternative with its turns
typedef struct
{
    unsigned int set;
    unsigned int source;
    unsigned int x;
    unsigned int y;
    unsigned int other;
} GridKey;

// A tile that the map shows. `found` is 1 where its set has it, and `image` is the place of its image. The numbers are
// those of its source, then its own. `turns` are the turns of the alternative tile, and `durations` are in frames
typedef struct
{
    GridKey key;
    unsigned int found;
    unsigned int image;
    double region[2];
    double margin[2];
    double gap[2];
    double corner[2];
    double span[2];
    double origin[2];
    double color[4];
    unsigned int turns;
    embed_u32 flags;
    unsigned int frames;
    unsigned int across;
    double apart[2];
    double speed;
    double durations[GRID_FRAMES];
    unsigned int slot;
} GridTile;

// The map on its way. The tables lie in cells that map_convert_godot.c takes
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    GridLayer *layers;
    unsigned int layers_count;
    GridSet *sets;
    unsigned int sets_count;
    GridCell *cells;
    GridKey *keys;
    unsigned int cells_count;
    GridTile *tiles;
    unsigned int tiles_count;
    char (*images)[GRID_PATH];
    unsigned int images_count;
    Reddo2dShadow *bytes;
} GridMap;

// a line of note onto the notes of the conversion, with the name `name` of a layer in it
void grid_noted(const GridMap *map, StatementWord name, const char *text);
// the word `at` of the walk as a number, 0 for another word
double grid_number(const AtlasWalk *walk, unsigned int at);
// whether the statement of the walk is the member `member` with a value
int grid_member(const AtlasWalk *walk, const char *member);
// the value of the key `key` in the head of the section of the walk, empty for none
StatementWord grid_key(const AtlasWalk *walk, const char *key);
int grid_same(StatementWord one, StatementWord other);

// The layers of the scene with their places and their data, whose bytes go onto `map->bytes`, and the tile sets that
// they name. The answer is REDDO2D_READ, REDDO2D_TABLE_FULL or REDDO2D_NO_CELL
unsigned int grid_scene_read(GridMap *map);
// The cells of each layer from the bytes, with their keys. A cell with no tile stays out. 1, or 0 with no cell of
// memory
int grid_cells_read(GridMap *map);
// The tiles of the table from their sets, with the grid of each set and the paths of the images. The answer is
// REDDO2D_READ, REDDO2D_TABLE_FULL, REDDO2D_TEXT_LONG or REDDO2D_NO_CELL
unsigned int grid_sets_read(GridMap *map);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert.h: a project of LDtk as map texts with the words of Tiled, one for each level. A game reads the text of a
// project as its first level, and the export of a project as Tiled writes each of them.
//
// A layer of tiles goes out as a layer for each tile that lies on another one. A tile between two places of the grid
// goes into an object group. An entity goes out as an object, with its fields as properties.
//
// A room of GameMaker is a project of one level. Its tilesets and its sprites are in files of their own, and the caller
// loads each of them
#ifndef REDDO2D_MAP_CONVERT_H
#define REDDO2D_MAP_CONVERT_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dMapConvertCfg Reddo2dMapConvertCfg;

// 1 where the `length` bytes at `text` are a text of a JSON file (json_text.h), by its first statement
int reddo2d_map_convert_is(const Reddo2dMapConvertCfg *args);
// 1 where that text is one of GameMaker, whose project is above the folder of its room
int reddo2d_map_convert_roomed(const Reddo2dMapConvertCfg *args);
// 1 where that text is one of a JSON file of Tiled. Its one level is the whole file: a map, a tileset or a template
int reddo2d_map_convert_tiled(const Reddo2dMapConvertCfg *args);
// The level `level` of the `length` bytes at `text` as a map text of Tiled onto `text_out`. The name of the level goes
// into `name_out` of REDDO2D_CHAIN_BYTES, and the count of the levels into `count_out`. A note goes onto `notes_out`
// for a thing of the level that Tiled does not have. The answer is REDDO2D_READ, or one of these refusals at the line
// in `line_out`:
// - REDDO2D_NAME_UNKNOWN for a project with no such level
// - REDDO2D_UNKNOWN for a text of another program, or one whose layers have no tile size
// - REDDO2D_TOO_LARGE for more tilesets or tiles than a map holds, or REDDO2D_NO_CELL
// - a refusal of the read of the text (json_text.h)
unsigned int reddo2d_map_convert_level(const Reddo2dMapConvertCfg *args);

// `file` loads the file at `path` of the project of GameMaker, or the project file itself for an empty path. It gives a
// cell of the temporary tier of `owner` with the bytes, and their count below REDDO2D_FILE_BYTES. 1, or 0 with no cell.
// A room with no such call has no layer of tiles and no image. `before` goes before the path of each image of a room,
// EMBED_NULL for paths from the folder of the project.
//
// A layer of LDtk with values shows them with the colors of the project. Then `values` is the start of the names of the
// images, `<values>.<layer>.png`, and with EMBED_NULL there the values stay out, as in a game. `picture` takes the
// `count` colors at `colors`, each a square of `size` pixels in one row. The first level gives each image. The answer
// is 1, or 0 where the write of the image fails
struct Reddo2dMapConvertCfg
{
    int (*picture)(void *context, const char *name, const embed_u32 *colors, unsigned int count, unsigned int size);
    const char *values;
    int (*file)(void *context, const char *path, char **bytes, embed_word *size);
    void *context;
    const char *before;
    const char *text;
    unsigned int length;
    unsigned int level;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    char *name_out;
    unsigned int *count_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    int (*is)(const Reddo2dMapConvertCfg *args);
    int (*roomed)(const Reddo2dMapConvertCfg *args);
    int (*tiled)(const Reddo2dMapConvertCfg *args);
    unsigned int (*level)(const Reddo2dMapConvertCfg *args);
} Reddo2dMapConvertNs;
EMBED_TABLE_LAYOUT(Reddo2dMapConvertNs, is, roomed, tiled, level);
EMBED_TABLE_STORAGE Reddo2dMapConvertNs reddo2d_map_convert EMBED_UNUSED = {
    .is = reddo2d_map_convert_is,
    .roomed = reddo2d_map_convert_roomed,
    .tiled = reddo2d_map_convert_tiled,
    .level = reddo2d_map_convert_level,
};

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert.h: a project of LDtk as map texts with the words of Tiled, one for each level. A game reads the text of a
// project as its first level, and the export of a project as Tiled writes each of them.
//
// A layer of tiles goes out as a layer for each tile that lies on another one. A tile between two places of the grid
// goes into an object group. An entity goes out as an object, with its fields as properties
#ifndef REDDO2D_MAP_CONVERT_H
#define REDDO2D_MAP_CONVERT_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"

typedef struct Reddo2dMapConvertCfg Reddo2dMapConvertCfg;

// 1 where the `length` bytes at `text` are a text of a JSON file (json_text.h), by its first statement
int reddo2d_map_convert_is(const Reddo2dMapConvertCfg *args);
// The level `level` of the `length` bytes at `text` as a map text of Tiled onto `text_out`. The name of the level goes
// into `name_out` of REDDO2D_CHAIN_BYTES, and the count of the levels into `count_out`. A note goes onto `notes_out`
// for a thing of the level that Tiled does not have. The answer is REDDO2D_READ, or one of these refusals at the line
// in `line_out`:
// - REDDO2D_NAME_UNKNOWN for a project with no such level
// - REDDO2D_UNKNOWN for a text of another program, or one whose layers have no tile size
// - REDDO2D_TOO_LARGE for more tilesets or tiles than a map holds, or REDDO2D_NO_CELL
// - a refusal of the read of the text (json_text.h)
unsigned int reddo2d_map_convert_level(const Reddo2dMapConvertCfg *args);

struct Reddo2dMapConvertCfg
{
    const char *text;
    unsigned int length;
    unsigned int level;
    PlatformText *text_out;
    PlatformText *notes_out;
    char *name_out;
    unsigned int *count_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    int (*is)(const Reddo2dMapConvertCfg *args);
    unsigned int (*level)(const Reddo2dMapConvertCfg *args);
} Reddo2dMapConvertNs;
EMBED_TABLE_LAYOUT(Reddo2dMapConvertNs, is, level);
EMBED_TABLE_STORAGE Reddo2dMapConvertNs reddo2d_map_convert EMBED_UNUSED = {
    .is = reddo2d_map_convert_is,
    .level = reddo2d_map_convert_level,
};

#endif

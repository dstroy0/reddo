// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level.h: a map text of Tiled as the text of a new project of LDtk, whose export is the `.ldtk` file
// (json_text.h). The project has the map as its one level.
//
// A layer of LDtk has one tileset. Thus a layer with the tiles of two becomes two layers. An object becomes an entity
// of its type, and its properties become fields. A thing that LDtk has no member for becomes a field with the prefix
// `tiled_`. Such things are the name of an object, its shape, its turn and its tile
#ifndef REDDO2D_MAP_LEVEL_H
#define REDDO2D_MAP_LEVEL_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dMapLevelCfg Reddo2dMapLevelCfg;

// The `length` bytes at `text`, a map text of Tiled, as the text of a project with the level `name` onto `text_out`. A
// note goes onto `notes_out` as `<line>: <text>` for a thing that a project can not have. The answer is REDDO2D_READ,
// or one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose root is not a map
// - REDDO2D_UNKNOWN for a map that is not orthogonal, for an infinite one, and for one whose tiles are no squares
// - REDDO2D_NUMBER for a number that does not read
// - REDDO2D_TEXT_LONG for a name past its bound
// - REDDO2D_TOO_LARGE for more than a project holds, or REDDO2D_NO_CELL
unsigned int reddo2d_map_level_put(const Reddo2dMapLevelCfg *args);

// `file` gives the tileset or the template at `path`, from the folder of the map, as its map text. That is a cell of
// the temporary tier of `owner` with its count of bytes. 1, or 0 for a file that does not read
//
// `image` gives the size of the image at `path` in pixels, as a map can leave that out. 1, or 0 for a file that does
// not read
struct Reddo2dMapLevelCfg
{
    int (*file)(void *context, const char *path, char **bytes, embed_word *size);
    int (*image)(void *context, const char *path, unsigned int *width, unsigned int *height);
    void *context;
    const char *text;
    unsigned int length;
    const char *name;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*put)(const Reddo2dMapLevelCfg *args);
} Reddo2dMapLevelNs;
EMBED_TABLE_LAYOUT(Reddo2dMapLevelNs, put);
EMBED_TABLE_STORAGE Reddo2dMapLevelNs reddo2d_map_level EMBED_UNUSED = {
    .put = reddo2d_map_level_put,
};

#endif

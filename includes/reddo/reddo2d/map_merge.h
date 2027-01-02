// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_merge.h: the maps of Tiled of a project of LDtk back into the text of that project. It is the way back of
// map_convert.h for LDtk.
//
// The tree of the project stays, and only what changed in Tiled goes into it. The call makes the map of each level
// again and compares it with the one that comes back. Thus a project whose maps have no change keeps each byte. The
// parts of a project that Tiled does not have stay as they are too: its rules, its definitions and its world.
//
// LDtk takes a tile of a layer from the number of its cell (its class LayerInstance). It takes the value of a field
// from the values of its editor (its class FieldInstance). The merge writes those, and the members beside them
#ifndef REDDO2D_MAP_MERGE_H
#define REDDO2D_MAP_MERGE_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dMapMergeCfg Reddo2dMapMergeCfg;

// The `length` bytes at `text`, the text of a project of LDtk, with its maps as its file onto `text_out`. A note goes
// onto `notes_out` as `<level>: <text>` for a change that a project does not take. The count of the changes goes into
// `changes_out`. The answer is REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_UNKNOWN for the text of another program
// - REDDO2D_UNREAD for a map that does not read
// - REDDO2D_TOO_LARGE for a text past its bound, or REDDO2D_NO_CELL
// - a refusal of the read of the text (json_text.h) or of the conversion (map_convert.h)
unsigned int reddo2d_map_merged(const Reddo2dMapMergeCfg *args);

// `map` gives the map text of the level `name` as a cell of the temporary tier of `owner`, with its count of bytes. It
// is 0 for a level with no map, which stays as it is, and below 0 for a map that does not read. `file` is that of
// map_convert.h, for a level with a file of its own. `level` takes the file of each such level, which is at `path` in
// the project: 1, or 0 for a file that it does not write
struct Reddo2dMapMergeCfg
{
    int (*map)(void *context, const char *name, char **bytes, embed_word *size);
    int (*file)(void *context, const char *path, char **bytes, embed_word *size);
    int (*level)(void *context, const char *path, const char *text, unsigned int length);
    void *context;
    const char *text;
    unsigned int length;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    unsigned int *changes_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*merged)(const Reddo2dMapMergeCfg *args);
} Reddo2dMapMergeNs;
EMBED_TABLE_LAYOUT(Reddo2dMapMergeNs, merged);
EMBED_TABLE_STORAGE Reddo2dMapMergeNs reddo2d_map_merge EMBED_UNUSED = {
    .merged = reddo2d_map_merged,
};

#endif

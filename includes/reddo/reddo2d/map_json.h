// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_json.h: a map text of Tiled as the JSON file of Tiled: a map, a tileset or a template. It is the way back of
// map_convert_tiled.c.
//
// The members and their order are those of the JSON writer of Tiled (its class MapToVariantConverter). A member that
// the writer always gives has its default there where the map text does not have it
#ifndef REDDO2D_MAP_JSON_H
#define REDDO2D_MAP_JSON_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dMapJsonCfg Reddo2dMapJsonCfg;

// The `length` bytes at `text`, a map text, as its JSON file onto `text_out`. What the root is goes into `root_out`,
// one of REDDO2D_JSON_MAP, REDDO2D_JSON_TILESET and REDDO2D_JSON_ASSET for a template. The answer is REDDO2D_READ, or
// one of these refusals at the line in `line_out`:
// - a refusal of the export of the text (map_text.h), or of the read of its file (xml.h)
// - REDDO2D_TOO_LARGE for a file past its bound, or REDDO2D_NO_CELL
//
// `version` is the version of Tiled that the file is for, EMBED_NULL for the newest form. It goes to the export of the
// text, and a ruleset of its own gives the members. `notes_out` takes the notes of that export
unsigned int reddo2d_map_json_put(const Reddo2dMapJsonCfg *args);

struct Reddo2dMapJsonCfg
{
    const char *text;
    unsigned int length;
    const char *version;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *root_out;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*put)(const Reddo2dMapJsonCfg *args);
} Reddo2dMapJsonNs;
EMBED_TABLE_LAYOUT(Reddo2dMapJsonNs, put);
EMBED_TABLE_STORAGE Reddo2dMapJsonNs reddo2d_map_json EMBED_UNUSED = {
    .put = reddo2d_map_json_put,
};

#endif

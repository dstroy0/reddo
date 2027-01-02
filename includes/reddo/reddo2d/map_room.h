// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room.h: a map text of Tiled as the text of a room of GameMaker, whose export is the file of the room
// (json_text.h). It is the way back of map_convert.h, and it reads the properties that the way there writes.
//
// A layer of a room has one tileset. Thus a layer with the tiles of two goes out as two layers. An instance has the
// type of its object as its object, and one with no type stays out
#ifndef REDDO2D_MAP_ROOM_H
#define REDDO2D_MAP_ROOM_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dMapRoomCfg Reddo2dMapRoomCfg;

// The `length` bytes at `text`, a map text of Tiled, as the text of the room `name` onto `text_out`. A note goes onto
// `notes_out` as `<line>: <text>` for a thing that a room does not have. The answer is REDDO2D_READ, or one of these
// refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose root is not a map
// - REDDO2D_UNKNOWN for a map that is not orthogonal, or an infinite one
// - REDDO2D_NUMBER for a number that does not read
// - REDDO2D_TOO_LARGE for more layers, tilesets or objects than a map holds, or REDDO2D_NO_CELL
unsigned int reddo2d_map_room_put(const Reddo2dMapRoomCfg *args);

struct Reddo2dMapRoomCfg
{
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
    unsigned int (*put)(const Reddo2dMapRoomCfg *args);
} Reddo2dMapRoomNs;
EMBED_TABLE_LAYOUT(Reddo2dMapRoomNs, put);
EMBED_TABLE_STORAGE Reddo2dMapRoomNs reddo2d_map_room EMBED_UNUSED = {
    .put = reddo2d_map_room_put,
};

#endif

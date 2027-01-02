// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text.h: a JSON file of a game engine as a text of reddo, and back. GameMaker has rooms, tilesets and sprites,
// and LDtk has projects and levels. DragonBones has skeletons and atlases, and Tiled has maps, tilesets and templates.
// TexturePacker and Aseprite have atlases. The atlas of Cocos2d is a property list, an XML file with the values of a
// JSON file (json_text_plist.c). RPG Maker MV and MZ have maps, tilesets and their other data.
//
// The words of the text are those of the map text where both have them.
//
// The ruleset of a program gives its records, the order and the defaults of their members, and the lines that its
// writer makes (rules.h). Thus the text leaves out each value that is the default, and the export makes each byte of
// the file again. A program that gives its members no fixed order has them in the text as the file has them. The first
// line of the text names the ruleset
#ifndef REDDO2D_JSON_TEXT_H
#define REDDO2D_JSON_TEXT_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dJsonTextCfg Reddo2dJsonTextCfg;

// the programs of the JSON files
#define REDDO2D_JSON_GAMEMAKER 0u
#define REDDO2D_JSON_LDTK 1u
#define REDDO2D_JSON_DRAGONBONES 2u
#define REDDO2D_JSON_TILED 3u
#define REDDO2D_JSON_TEXTUREPACKER 4u
#define REDDO2D_JSON_COCOS 5u
#define REDDO2D_JSON_RPGMAKER 6u

// what the root of a file is: a map, a tileset, a sprite, a level, a skeleton, an atlas, or another thing
#define REDDO2D_JSON_MAP 0u
#define REDDO2D_JSON_TILESET 1u
#define REDDO2D_JSON_SPRITE 2u
#define REDDO2D_JSON_LEVEL 3u
#define REDDO2D_JSON_SKELETON 4u
#define REDDO2D_JSON_ATLAS 5u
#define REDDO2D_JSON_ASSET 6u

// The `length` bytes at `text`, a JSON file of the program `program`, as a text onto `text_out`. What the root is goes
// into `root_out`. A note goes onto `notes_out` where the export would not give each byte of the file. The answer is
// REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_UNKNOWN for an element that is no value of a property list
// - REDDO2D_MARKUP for bytes that are not JSON, and REDDO2D_RANGE for brackets deeper than 48 levels
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_json_text_imported(const Reddo2dJsonTextCfg *args);
// The `length` bytes at `text`, such a text, as its JSON file onto `text_out`, with what the root is in `root_out`. The
// answer is REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement does not name a ruleset of `program`
// - REDDO2D_UNKNOWN for a statement or a key that has no place there
// - REDDO2D_WORD_COUNT for a key with no value, or for a member with no default that the text leaves out
// - REDDO2D_MARKUP for a body with no `end`, REDDO2D_NUMBER for a row that is not numbers, and REDDO2D_RANGE
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
//
// The words after an `end` and the lines after the root are no part of the file, and each gives a note onto
// `notes_out`. With `keeps` at 1 the root has a member with the bytes of the text that the file has no place for
// (json_text_kept.c). The import then gives the same text again. A file with no place for the member gives a note
unsigned int reddo2d_json_text_exported(const Reddo2dJsonTextCfg *args);

struct Reddo2dJsonTextCfg
{
    const char *text;
    unsigned int length;
    unsigned int program;
    int keeps;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *root_out;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*imported)(const Reddo2dJsonTextCfg *args);
    unsigned int (*exported)(const Reddo2dJsonTextCfg *args);
} Reddo2dJsonTextNs;
EMBED_TABLE_LAYOUT(Reddo2dJsonTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dJsonTextNs reddo2d_json_text EMBED_UNUSED = {
    .imported = reddo2d_json_text_imported,
    .exported = reddo2d_json_text_exported,
};

#endif

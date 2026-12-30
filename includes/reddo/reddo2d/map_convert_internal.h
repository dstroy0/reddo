// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_internal.h: what the conversion of a level of LDtk and that of a room of GameMaker share (map_convert.h)
#ifndef REDDO2D_MAP_CONVERT_INTERNAL_H
#define REDDO2D_MAP_CONVERT_INTERNAL_H
#include "json_text_internal.h"
#include "map.h"
#include "map_convert.h"

// A tileset of the map: the number or the name that its layers have, its first gid, and the size of its tiles
typedef struct
{
    double uid;
    StatementWord name;
    unsigned int first;
    unsigned int size;
    unsigned int down;
} ConvertTileset;

// A conversion: its caller, the tree with its ruleset, and the output with its notes. Then come the tilesets with their
// count. `grid` is the size of a tile of the map, `columns` and `rows` are those of a room, and `layer` and `object`
// are the next numbers of each. `gids` and `seen` have a place for each tile of a layer. `seen` is the count of the
// tiles that a pass met there
typedef struct
{
    const Reddo2dMapConvertCfg *args;
    const JsonTree *tree;
    const Reddo2dRules *rules;
    VerbaLinea *out;
    PlatformText *notes;
    ConvertTileset tilesets[REDDO2D_MAP_TILESETS];
    unsigned int tilesets_count;
    unsigned int grid;
    unsigned int columns;
    unsigned int rows;
    unsigned int layer;
    unsigned int object;
    embed_u32 *gids;
    embed_u32 *seen;
    unsigned int places;
} Convert;

// the member of the key `key` in the object at `at`, REDDO2D_NONE for none
unsigned int convert_member(const Convert *convert, unsigned int at, const char *key);
// The text of the key `key` in the object at `at`, empty for none and for `null`. That of a reference is its name
StatementWord convert_text(const Convert *convert, unsigned int at, const char *key);
// The number at the place `which` of the key `key` in the object at `at`, `other` for none. A list has more than one
double convert_number(const Convert *convert, unsigned int at, const char *key, unsigned int which, double other);
// the number of the key `key` as a count, 0 for one that is no count
unsigned int convert_count(const Convert *convert, unsigned int at, const char *key);
// The key `key` with the text `text` onto the map. The text goes in quotes, and a bracket of XML as its entity
void convert_text_put(const Convert *convert, const char *key, StatementWord text);
// the key `key` with the number `number` onto the map
void convert_number_put(const Convert *convert, const char *key, double number);
// a note of the thing `name` onto the notes: `<name>: <text>`
void convert_noted(const Convert *convert, StatementWord name, const char *text);
// the words of the terminated text `text` of a path or of the ruleset
StatementWord convert_word(const char *text);

// The room of `convert`, the root of its tree, onto the map. The answer is REDDO2D_READ, or a refusal
unsigned int convert_room_put(Convert *convert);

#endif

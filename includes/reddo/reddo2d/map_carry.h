// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_carry.h: what a room of GameMaker has and Tiled has no word for, as properties of the map text. The way to Tiled
// (map_convert_room.c) puts them there, and the way back (map_room.c) takes them.
//
// A key of a statement of the room is a property `gamemaker.<key>` with its word. A statement of its body is a property
// `gamemaker.body.<number>` with its line. Tiled puts the properties of a thing in the order of their names, and thus
// the number has four digits
#ifndef REDDO2D_MAP_CARRY_H
#define REDDO2D_MAP_CARRY_H
#include "statement.h"

#define MAP_CARRY "gamemaker."
#define MAP_CARRY_BODY "body."
// Here are the keys that the two ways give to the properties of their own. The first one has the words of an object
// whose members are not those of its record. Its statement has the word `object` after its name
#define MAP_CARRY_LINE "line"
#define MAP_CARRY_FORMAT "format"
// the lines for the blanks of the file, each with its number (json_text_blank.c)
#define MAP_CARRY_BLANK "blank."
#define MAP_CARRY_NAME "name"
#define MAP_CARRY_SIZE "size"
#define MAP_CARRY_LAYER "layer"
#define MAP_CARRY_DEPTH "depth"
#define MAP_CARRY_GROUND "ground"
#define MAP_CARRY_ASSET "asset"
#define MAP_CARRY_ORDER "order"
#define MAP_CARRY_ORDER_PATH "order.path"
#define MAP_CARRY_EMPTY "empty"
#define MAP_CARRY_TILESET "tileset"
#define MAP_CARRY_WIDTH "width"
#define MAP_CARRY_HEIGHT "height"
// the properties of a tile whose image is a sprite: the origin of the sprite
#define MAP_ORIGIN_X "originx"
#define MAP_ORIGIN_Y "originy"

// the tilesets of a map of another program at most, as each image of a project can be one
#define MAP_CARRY_TILESETS 256u

// The id of a sprite of GameMaker 2.0, and the name of the sprite that it belongs to
#define MAP_CARRY_IMAGE "image"
#define MAP_CARRY_IMAGE_NAME "image.name"
// The id of the object of an instance of GameMaker 2.0, and the type of the object of Tiled that it belongs to. Another
// type has no id here
#define MAP_CARRY_OBJECT "object"
#define MAP_CARRY_OBJECT_TYPE "object.type"

// A sprite with its size and its origin, and the place of an asset in a room: its origin, its scale and its turn
typedef struct
{
    double width;
    double height;
    double origin_x;
    double origin_y;
} MapSprite;
typedef struct
{
    double x;
    double y;
    double across;
    double down;
    double turn;
} MapPlace;
// The picture of an asset as an object of Tiled. It has the corner at its bottom left, its size with no sign, and its
// turn with the clock. `across` and `down` are 1 for a flip
typedef struct
{
    double x;
    double y;
    double width;
    double height;
    double turn;
    int across;
    int down;
} MapPicture;

// the picture of the sprite `sprite` at the place `place`, and the way back
MapPicture map_picture_of(const MapSprite *sprite, const MapPlace *place);
MapPlace map_picture_back(const MapSprite *sprite, const MapPicture *picture);

// The statement at `at` of the `length` bytes at `text`. The properties go onto `out` after `blanks` blanks, and with
// EMBED_NULL there they only count. `skip` has the keys that go another way, and `things` the first words of the
// statements of the body that do. Each ends at EMBED_NULL
typedef struct
{
    VerbaLinea *out;
    const char *text;
    unsigned int length;
    unsigned int at;
    unsigned int blanks;
    const char *const *skip;
    const char *const *things;
} MapCarryCfg;

// Whether the line `line` has the members of an object with no look at its record: `<record> object <name> <value>`
int map_carry_plain(StatementLine line);
// the properties of the statement of `args` onto its output: their count. A line as above goes whole, with its body
unsigned int map_carry_put(const MapCarryCfg *args);
// a property of the key `key` with the word `value` onto `out` after `blanks` blanks
void map_carry_word_put(VerbaLinea *out, unsigned int blanks, const char *key, StatementWord value);
// a property of the key `key` with the number `value` onto `out` after `blanks` blanks
void map_carry_number_put(VerbaLinea *out, unsigned int blanks, const char *key, double value);
// The number `number` of an instance onto `out`. GameMaker has a point in each of them
void map_carry_real_put(VerbaLinea *out, double number);
// The key of the property of the name `name` into `key`. 1, or 0 for a property with another prefix
int map_carry_key(StatementWord name, StatementWord *key);
// the word `word` onto `out` with an entity for each byte that has one
void map_carry_escaped_put(VerbaLinea *out, StatementWord word);
// the word `value` of a property onto `out` as the text that it has in the room
void map_carry_back(VerbaLinea *out, StatementWord value);
// The text `text` of a JSON file, with the escapes of JSON, onto `out` as a value of a map
void map_carry_json_shown(VerbaLinea *out, StatementWord text);
// The value `value` of a map, or the lines of its body, onto `out` as a text of a JSON file
void map_carry_json_put(VerbaLinea *out, StatementWord value);
// The statements `line` from the place `at` on of the `length` bytes at `text`, which are a value of more than one line
StatementWord map_carry_lines(const char *text, unsigned int length, unsigned int at);
// The kind of the record `word`, its name up to a `_`. A record with a second layout of the same type has the name of
// the first one with an end, as `layer_rows`
StatementWord map_carry_kind(StatementWord word);
// whether `word` is one of the words of `list`, which ends at EMBED_NULL
int map_carry_listed(StatementWord word, const char *const *list);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_carry.h: what a room of GameMaker has and Tiled has no word for, as properties of the map text. The way to Tiled
// (map_convert_room.c) puts them there, and the way back (map_room.c) takes them.
//
// A key of a statement of the room is a property `gamemaker.<key>` with its word. A statement of its body is a property
// `gamemaker.body.<number>` with its line. Tiled puts the properties of a thing in the order of their names, and thus
// the number has four digits.
//
// The two ways have properties of their own too, whose keys are words of map_words.rrs:
// - `turned` has the tiles whose number Tiled has no place for. It has the place of each in the layer, and then its
//   number. One is an empty place with a turn or a flip, and another one has bits that GameMaker gives no name
// - `line` has the words of an object whose members are not those of its record. Its statement has the word `object`
//   after its name
// - `blank.<number>` has a line for the blanks of the file (json_text_blank.c)
// - `image` has the id of a sprite of GameMaker 2.0, and `image.name` the name of the sprite that it belongs to
// - `object` has the id of the object of an instance there, and `object.type` the type of the object of Tiled that it
//   belongs to. Another type has no id here
// - `originx` and `originy` are the origin of the sprite of a tile, with no `gamemaker.` before them
#ifndef REDDO2D_MAP_CARRY_H
#define REDDO2D_MAP_CARRY_H
#include "map_words.h"
#include "statement.h"

// the tilesets of a map of another program at most, as each image of a project can be one
#define MAP_CARRY_TILESETS 256u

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
    unsigned int skip;
    unsigned int things;
} MapCarryCfg;

// Whether the line `line` has the members of an object with no look at its record: `<record> object <name> <value>`
int map_carry_plain(StatementLine line);
// the properties of the statement of `args` onto its output: their count. A line as above goes whole, with its body
unsigned int map_carry_put(const MapCarryCfg *args);
// A property of the key with the code `key`, a MAP_WORD_*, onto `out` after `blanks` blanks, with the word `value` or
// with the number `value`
void map_carry_word_put(VerbaLinea *out, unsigned int blanks, unsigned int key, StatementWord value);
void map_carry_number_put(VerbaLinea *out, unsigned int blanks, unsigned int key, double value);
// The start of such a property, whose value the caller puts out up to map_carry_ended. `number` goes after the key, and
// 0 is none
void map_carry_begun(VerbaLinea *out, unsigned int blanks, unsigned int key, unsigned int number);
void map_carry_ended(VerbaLinea *out);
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
// whether `word` is one of the words of the table `table`, a MAP_WORDS_*. MAP_WORDS_TABLES has none
int map_carry_listed(StatementWord word, unsigned int table);

#endif

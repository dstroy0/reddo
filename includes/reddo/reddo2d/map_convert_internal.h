// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_internal.h: what the conversion of a level of LDtk and that of a room of GameMaker share (map_convert.h)
#ifndef REDDO2D_MAP_CONVERT_INTERNAL_H
#define REDDO2D_MAP_CONVERT_INTERNAL_H
#include "json_text_internal.h"
#include "map.h"
#include "map_carry.h"
#include "map_convert.h"
#include "map_words.h"

// A tileset of the map: the number or the name that its layers have, its first gid, and the size of its tiles. `count`
// is the count of its tiles in a project of LDtk. `values` is the list of the values of a grid whose colors are the
// tiles, and 0 for a tileset with an image of the project.
//
// LDtk counts a part of a tile at the right of an image as a column, and Tiled does not. `columns` is the count of
// LDtk, and `wide` that of Tiled. `spacing` and `margin` are those of the image
typedef struct
{
    double uid;
    StatementWord name;
    unsigned int first;
    unsigned int size;
    unsigned int down;
    unsigned int count;
    unsigned int values;
    unsigned int columns;
    unsigned int wide;
    unsigned int spacing;
    unsigned int margin;
} ConvertTileset;

// What a layer or an object of the map comes from: its id there, its node in the tree, and its kind. `part` is the
// count of the tiles below it on the same place, and `layer` is the node of the layer. The node of tiles is that of
// their list
#define CONVERT_TILES 0u
#define CONVERT_VALUES 1u
#define CONVERT_LOOSE 2u
#define CONVERT_ENTITIES 3u
#define CONVERT_ENTITY 4u
#define CONVERT_TILE 5u
#define CONVERT_VALUE 6u
#define CONVERT_BACKGROUND 7u
typedef struct
{
    unsigned int id;
    unsigned int node;
    unsigned int layer;
    unsigned int part;
    unsigned int kind;
} ConvertTrace;

// a file of the project as its tree. Its words lie in `text`, and thus the text stays as long as they do
typedef struct
{
    Reddo2dShadow text;
    JsonBuilt built;
    int read;
} ConvertFile;

// A sprite of a room: its name there, its size, its origin, and the path of the image of its first frame
typedef struct
{
    StatementWord word;
    unsigned int width;
    unsigned int height;
    double origin_x;
    double origin_y;
    char image[REDDO2D_MAP_PATH_BYTES];
} ConvertSprite;

// A place in the creation order of a room: the name of the instance, its number from 1, and its object in the tree.
// `found` is 1 where a layer has the instance
typedef struct
{
    StatementWord name;
    unsigned int place;
    unsigned int at;
    unsigned int found;
} ConvertOrder;

// The types of a field, as the first ones of tiled.rrs. Their words in LDtk are a table of map_words.rrs
#define CONVERT_TYPE_STRING 0u
#define CONVERT_TYPE_BOOL 1u
#define CONVERT_TYPE_INT 2u
#define CONVERT_TYPE_FLOAT 3u
#define CONVERT_TYPE_COLOR 4u

// A value of a statement that the conversion works out: the code of its key, and its kind. It is a number, a text in
// quotes, or a string of JSON with its escapes. It can be a word too, or the word of a code in the table of its row.
// Then come a value that stays out, also where the object has such a member, and a number with 15 digits
#define CONVERT_NUMBER 0u
#define CONVERT_TEXT 1u
#define CONVERT_SHOWN 2u
#define CONVERT_PLAIN 3u
#define CONVERT_CODE 4u
#define CONVERT_AWAY 5u
#define CONVERT_LONG 6u
typedef struct
{
    unsigned int key;
    unsigned int kind;
    unsigned int code;
    double number;
    StatementWord text;
} ConvertGiven;

// A conversion: its caller, the tree with its ruleset, and the output with its notes. Then come the tilesets with their
// count. `grid` is the size of a tile of the map, `columns` and `rows` are those of a room, and `layer` and `object`
// are the next numbers of each. `gids` and `seen` have a place for each tile of a layer. `seen` is the count of the
// tiles that a pass met there.
//
// `carried` is 1 for a room, whose other members go along as properties (map_carry.h). Then come the sprites of its
// assets with the gid of the first one, and its creation order, each in the order of the names. `unordered` is 1 for a
// room with instances and an empty creation order.
//
// `defs` is the conversion with the definitions of the project, for a level with a file of its own. `trace` has room
// for `trace_room` layers and objects, and `trace_count` counts them all. `map` is the ruleset of the statements of
// a map, with its cell
typedef struct Convert Convert;
struct Convert
{
    const Reddo2dMapConvertCfg *args;
    const JsonTree *tree;
    const Reddo2dRules *rules;
    VerbaLinea *out;
    Reddo2dShadow *notes;
    ConvertTileset tilesets[MAP_CARRY_TILESETS];
    unsigned int tilesets_count;
    unsigned int grid;
    unsigned int columns;
    unsigned int rows;
    unsigned int layer;
    unsigned int object;
    embed_u32 *gids;
    embed_u32 *seen;
    unsigned int places;
    int carried;
    ConvertSprite *sprites;
    unsigned int sprites_count;
    unsigned int sprites_first;
    ConvertOrder *orders;
    unsigned int orders_count;
    int unordered;
    const Convert *defs;
    ConvertTrace *trace;
    unsigned int trace_room;
    unsigned int trace_count;
    Reddo2dRules map;
    void *cell;
};

// The statements of the map into `convert`, which has its caller. The answer is REDDO2D_READ, or a refusal. The cell
// goes back in the second call, also after a refusal (map_convert_statement.c)
unsigned int convert_words_begun(Convert *convert);
void convert_words_ended(Convert *convert);
// the code of the type `type` of a field of LDtk, and that of a string for a word with no type
unsigned int convert_type(StatementWord type);
// A value of a statement. The first two calls give a number, and the second keeps 15 digits. Then come the word of a
// code of its row, a text of the kind `kind`, and the word of a code of map_words.h. The last call leaves the key out
ConvertGiven convert_counted(unsigned int key, double number);
ConvertGiven convert_long(unsigned int key, double number);
ConvertGiven convert_coded(unsigned int key, unsigned int code);
ConvertGiven convert_texted(unsigned int key, unsigned int kind, StatementWord text);
ConvertGiven convert_worded(unsigned int key, unsigned int code);
ConvertGiven convert_away(unsigned int key);
// The statement `statement` at the depth `depth` onto the map, with no line end. Each key has its value of the `count`
// values at `given`, and else the member of that key in the object at `at`. REDDO2D_NONE is for no object
void convert_statement_put(const Convert *convert, unsigned int depth, unsigned int statement, unsigned int at,
                           const ConvertGiven *given, unsigned int count);
// the mark of a body after a statement, and the end of the body at the depth `depth`
void convert_body_put(const Convert *convert);
void convert_end_put(const Convert *convert, unsigned int depth);

// The image at `source` at the depth `depth`, with its size, and with none for two numbers of 0
void convert_image_put(const Convert *convert, unsigned int depth, StatementWord source, double width, double height);
// the tiles of a layer in rows, which begin here
void convert_data_begun(const Convert *convert);
// the properties at the depth `depth`, which begin here
void convert_properties_begun(const Convert *convert, unsigned int depth);
// the property with the name of the code `name`, one of the types above, and the value `value`
void convert_property_put(const Convert *convert, unsigned int depth, unsigned int name, unsigned int type,
                          ConvertGiven value);

// The member of the key with the code `code` in the object at `at`, REDDO2D_NONE for none. Each code of a key is a
// MAP_WORD_* (map_words.h)
unsigned int convert_member(const Convert *convert, unsigned int at, unsigned int code);
// The text of that key, empty for none and for `null`. That of a reference is its name
StatementWord convert_text(const Convert *convert, unsigned int at, unsigned int code);
// The number at the place `which` of that key, `other` for none. A list has more than one
double convert_number(const Convert *convert, unsigned int at, unsigned int code, unsigned int which, double other);
// the number of that key as a count, 0 for one that is no count
unsigned int convert_count(const Convert *convert, unsigned int at, unsigned int code);
// whether the text of that key is the word of the code `word`
int convert_is(const Convert *convert, unsigned int at, unsigned int code, unsigned int word);
// the text and the number of a key that a row of a ruleset has
StatementWord convert_key_text(const Convert *convert, unsigned int at, const char *key);
double convert_key_number(const Convert *convert, unsigned int at, const char *key, unsigned int which, double other);
// The key `key` with the text `text` onto the map. The text goes in quotes, and a bracket of XML as its entity
void convert_text_put(const Convert *convert, const char *key, StatementWord text);
// the key `key` with the number `number` onto the map
void convert_number_put(const Convert *convert, const char *key, double number);
// a note of the thing `name` onto the notes: `<name>: <text>`
void convert_noted(const Convert *convert, StatementWord name, const char *text);
// the words of the terminated text `text` of a path or of the ruleset
StatementWord convert_word(const char *text);
// The text of a JSON file of Tiled as a map text (map_convert_tiled.c). The answer is REDDO2D_READ, or a refusal
unsigned int convert_tiled_put(Convert *convert);

// the layer or the object `id` of the map onto the trace
void convert_traced(Convert *convert, unsigned int kind, unsigned int id, const ConvertTrace *from);
// The file at `path` of the project as its tree of the program `program` into `file`. 1, or 0 for one that does not
// read
int convert_file_loaded(const Convert *convert, const char *path, unsigned int program, ConvertFile *file);
void convert_file_ended(const Convert *convert, ConvertFile *file);
// the program of the format that the first statement of the text of `args` names
unsigned int convert_program(const Reddo2dMapConvertCfg *args);
// The place of the line of the statement of the object at `at`, REDDO2D_NONE for an object with no word in the text.
// The conversion has `carried`
unsigned int convert_line(const Convert *convert, unsigned int at);
// the tileset of the project that the layer at `at` has, EMBED_NULL for none
const ConvertTileset *convert_tileset(const Convert *convert, unsigned int at);
// The place of the tile at `at` in a layer of `columns` by `rows` tiles of `size` pixels, REDDO2D_NONE for a tile that
// is not on the grid
unsigned int convert_place(const Convert *convert, unsigned int at, unsigned int size, unsigned int columns,
                           unsigned int rows);
// The level `which` of the project, which can lie in a world. The count of the levels goes into `count`. The answer is
// its place, or REDDO2D_NONE
unsigned int convert_found(const Convert *convert, unsigned int which, unsigned int *count);
// The level at `level` of the tree of a project of LDtk onto the map. The answer is REDDO2D_READ, or a refusal
unsigned int convert_level_put(Convert *convert, unsigned int level);
// The place of the tile of the value `value` in the tileset `tileset` from its first gid on, REDDO2D_NONE for a value
// with no color
unsigned int convert_value_place(const Convert *convert, const ConvertTileset *tileset, double value);
// The tileset of the colors of the layer at `at`, EMBED_NULL for none
const ConvertTileset *convert_value_tileset(const Convert *convert, unsigned int at);

// The room of `convert`, the root of its tree, onto the map. The answer is REDDO2D_READ, or a refusal
unsigned int convert_room_put(Convert *convert);

// Whether the object at `at` is of the record with the name of the code `name`
int convert_room_is(const Convert *convert, unsigned int at, unsigned int name);
// The sprite `word` into `sprite`. 1, or 0 for one that is not there or has no frame
int convert_room_sprite(const Convert *convert, StatementWord word, ConvertSprite *sprite);
// the image of the sprite `sprite` at the depth `depth`
void convert_room_image_put(const Convert *convert, const ConvertSprite *sprite, unsigned int depth);
// The color `color` of GameMaker, which has the red in its low byte, as `#rrggbb`, or as `#aarrggbb` with `alpha`. It
// goes into the CONVERT_COLOR_BYTES bytes at `text`
#define CONVERT_COLOR_BYTES 16u
StatementWord convert_room_color(char *text, double color, int alpha);
// the property with the color `color` of the thing, where it has one
void convert_room_color_put(const Convert *convert, double color);
// whether the way back writes the number `back` of the key `key` as the word that the object at `at` has. `real` is 1
// for a number that always has a point
int convert_same(const Convert *convert, unsigned int at, unsigned int key, double back, int real);
// The word of the key `key` of the object at `at` as a property after `blanks` blanks, where convert_same gives 0. The
// way back takes it where its number is next to that of the map
void convert_kept_put(const Convert *convert, unsigned int at, unsigned int blanks, unsigned int key, double back,
                      int real);
// the number `number` with the six digits that a save of Tiled keeps
double convert_six(double number);
// the number `number` with `digits` digits, 15 of them for one of convert_long
double convert_digits(double number, unsigned int digits);
// whether the object at `at` has other members than its record, and thus goes along whole (map_carry.h)
int convert_plain(const Convert *convert, unsigned int at);
// the first word of the statement of the object at `at`
StatementWord convert_first_word(const Convert *convert, unsigned int at);
// The id `word` of the sprite `sprite` with the name that it belongs to, where the room has no name for it. They are
// properties after `blanks` blanks
void convert_image_id_put(const Convert *convert, StatementWord word, const ConvertSprite *sprite, unsigned int blanks);
// a property of the name `name` with the number `number`, where it is not 1
void convert_room_scale_put(const Convert *convert, unsigned int name, double number);
// whether the text of the room gives the word `word`, and not a default of the ruleset
int convert_given(const Convert *convert, StatementWord word);
// The words of the object at `at` that Tiled has no word for, as properties (map_carry.h). `skip` and `things` are
// those of map_carry.h. The answer is their count, and with 0 for `blanks` they only count
unsigned int convert_carry_put(const Convert *convert, unsigned int at, unsigned int blanks, unsigned int skip,
                               unsigned int things);

// The sprites of the assets of the room into `sprites`. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
unsigned int convert_sprites_begun(Convert *convert);
// The sprites as a tileset with an image for each tile, after the other tilesets. The answer is REDDO2D_READ, or
// REDDO2D_TOO_LARGE for more than a map holds
unsigned int convert_sprites_put(Convert *convert);
// the assets of the layer at `at` as objects
void convert_assets_put(Convert *convert, unsigned int at);
// The creation order of the room into `orders`, empty where it is the order of the layers. The answer is REDDO2D_READ,
// or REDDO2D_NO_CELL
unsigned int convert_orders_begun(Convert *convert);
// the place of the instance `name` in the creation order, EMBED_NULL for none
ConvertOrder *convert_order(const Convert *convert, StatementWord name);
// the cells of the two calls that begin
void convert_assets_ended(Convert *convert);

#endif

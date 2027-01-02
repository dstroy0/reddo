// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_internal.h: what the conversion of a level of LDtk and that of a room of GameMaker share (map_convert.h)
#ifndef REDDO2D_MAP_CONVERT_INTERNAL_H
#define REDDO2D_MAP_CONVERT_INTERNAL_H
#include "json_text_internal.h"
#include "map.h"
#include "map_carry.h"
#include "map_convert.h"

// A tileset of the map: the number or the name that its layers have, its first gid, and the size of its tiles. `count`
// is the count of its tiles in a project of LDtk. `values` is the list of the values of a grid whose colors are the
// tiles, // and 0 for a tileset with an image of the project.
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
// count // of the tiles below it on the same place, and `layer` is the node of the layer. The node of tiles is that of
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
    PlatformText text;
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

// The words that a conversion looks for, by their codes in the first table of ldtk_tiled.rrs, and the count of them.
// The second table has the types of a field
#define CONVERT_WORD_NULL 0u
#define CONVERT_WORD_NAME 1u
#define CONVERT_WORD_LEVEL 2u
#define CONVERT_WORD_DEFS 3u
#define CONVERT_WORD_LAYERS 4u
#define CONVERT_WORD_TILESETS 5u
#define CONVERT_WORD_IDENTIFIER 6u
#define CONVERT_WORD_UID 7u
#define CONVERT_WORD_LAYER_DEF_UID 8u
#define CONVERT_WORD_GRID_SIZE 9u
#define CONVERT_WORD_INT_GRID_VALUES 10u
#define CONVERT_WORD_VALUE 11u
#define CONVERT_WORD_COLOR 12u
#define CONVERT_WORD_IMAGE 13u
#define CONVERT_WORD_IMAGEWIDTH 14u
#define CONVERT_WORD_IMAGEHEIGHT 15u
#define CONVERT_WORD_ROWS 16u
#define CONVERT_WORD_COLUMNS 17u
#define CONVERT_WORD_PARALLAX_FACTOR_X 18u
#define CONVERT_WORD_PARALLAX_FACTOR_Y 19u
#define CONVERT_WORD_BG_REL_PATH 20u
#define CONVERT_WORD_BACKGROUND_PLACE 21u
#define CONVERT_WORD_SCALE 22u
#define CONVERT_WORD_CROP_RECT 23u
#define CONVERT_WORD_TOP_LEFT_PX 24u
#define CONVERT_WORD_EXTERNAL_REL_PATH 25u
#define CONVERT_WORD_FIELD_INSTANCES 26u
#define CONVERT_WORD_TYPE 27u
#define CONVERT_WORD_TYPE_ENTITIES 28u
#define CONVERT_WORD_TYPE_TILES 29u
#define CONVERT_WORD_OBJECTS 30u
#define CONVERT_WORD_TILES 31u
#define CONVERT_WORD_AUTOTILES 32u
#define CONVERT_WORD_DATA 33u
#define CONVERT_WORD_TILESET 34u
#define CONVERT_WORD_AT 35u
#define CONVERT_WORD_FLIP 36u
#define CONVERT_WORD_TILE 37u
#define CONVERT_WORD_PIVOT 38u
#define CONVERT_WORD_FIELDS 39u
#define CONVERT_WORD_IID 40u
#define CONVERT_WORD_MAP 41u
#define CONVERT_WORD_LAYER 42u
#define CONVERT_WORD_OBJECTGROUP 43u
#define CONVERT_WORD_IMAGELAYER 44u
#define CONVERT_WORD_OBJECT 45u
#define CONVERT_WORD_PROPERTIES 46u
#define CONVERT_WORD_PROPERTY 47u
#define CONVERT_WORD_END 48u
#define CONVERT_WORD_VERSION 49u
#define CONVERT_WORD_ORIENTATION 50u
#define CONVERT_WORD_RENDERORDER 51u
#define CONVERT_WORD_INFINITE 52u
#define CONVERT_WORD_WIDTH 53u
#define CONVERT_WORD_HEIGHT 54u
#define CONVERT_WORD_TILEWIDTH 55u
#define CONVERT_WORD_TILEHEIGHT 56u
#define CONVERT_WORD_FIRSTGID 57u
#define CONVERT_WORD_CLASS 58u
#define CONVERT_WORD_SPACING 59u
#define CONVERT_WORD_MARGIN 60u
#define CONVERT_WORD_TILECOUNT 61u
#define CONVERT_WORD_SOURCE 62u
#define CONVERT_WORD_ID 63u
#define CONVERT_WORD_GID 64u
#define CONVERT_WORD_X 65u
#define CONVERT_WORD_Y 66u
#define CONVERT_WORD_VISIBLE 67u
#define CONVERT_WORD_PARALLAXX 68u
#define CONVERT_WORD_PARALLAXY 69u
#define CONVERT_WORD_OFFSETX 70u
#define CONVERT_WORD_OFFSETY 71u
#define CONVERT_WORD_ENCODING 72u
#define CONVERT_WORD_MAP_VERSION 73u
#define CONVERT_WORD_RIGHT_DOWN 74u
#define CONVERT_WORD_CSV 75u
#define CONVERT_WORD_PART 76u
#define CONVERT_WORD_VALUES 77u
#define CONVERT_WORD_BACKGROUND 78u
#define CONVERT_WORD_ENTITY_IID 79u
#define CONVERT_WORD_PNG 80u
#define CONVERT_WORDS 81u
#define CONVERT_TYPES 1u
#define CONVERT_TABLES 2u

// A value of a statement that the conversion works out: the code of its key, and its kind. It is a number, a text in
// quotes, or a string of JSON with its escapes. It can be a word too, or the word of a code in the table of its row. A
// value of the last kind stays out, also where the object has such a member
#define CONVERT_NUMBER 0u
#define CONVERT_TEXT 1u
#define CONVERT_SHOWN 2u
#define CONVERT_PLAIN 3u
#define CONVERT_CODE 4u
#define CONVERT_AWAY 5u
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
// for `trace_room` layers and objects, and `trace_count` counts them all. `words` is the ruleset of the words above,
// and `map` that of the statements of a map, with the cell of each
typedef struct Convert Convert;
struct Convert
{
    const Reddo2dMapConvertCfg *args;
    const JsonTree *tree;
    const Reddo2dRules *rules;
    VerbaLinea *out;
    PlatformText *notes;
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
    Reddo2dRules words;
    Reddo2dRules map;
    void *cells[2];
};

// The words and the statements of the map into `convert`, which has its caller. The answer is REDDO2D_READ, or a
// refusal. The cells go back in the second call, also after a refusal (map_convert_statement.c)
unsigned int convert_words_begun(Convert *convert);
void convert_words_ended(Convert *convert);
// the word of the code `code`, a CONVERT_WORD_*
const char *convert_word_at(const Convert *convert, unsigned int code);
// the code of the type `type` of a field, and that of a string for a word with no type
unsigned int convert_type(const Convert *convert, StatementWord type);
// a value of a statement: a number, the word of a code, a text of the kind `kind`, and a word of this file
ConvertGiven convert_counted(unsigned int key, double number);
ConvertGiven convert_coded(unsigned int key, unsigned int code);
ConvertGiven convert_texted(unsigned int key, unsigned int kind, StatementWord text);
ConvertGiven convert_worded(const Convert *convert, unsigned int key, unsigned int code);
// The statement `statement` at the depth `depth` onto the map, with no line end. Each key has its value of the `count`
// values at `given`, and else the member of that key in the object at `at`. REDDO2D_NONE is for no object
void convert_statement_put(const Convert *convert, unsigned int depth, unsigned int statement, unsigned int at,
                           const ConvertGiven *given, unsigned int count);
// the mark of a body after a statement, and the end of the body at the depth `depth`
void convert_body_put(const Convert *convert);
void convert_end_put(const Convert *convert, unsigned int depth);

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

// Whether the object at `at` is of the record `name`
int convert_room_is(const Convert *convert, unsigned int at, const char *name);
// The sprite `word` into `sprite`. 1, or 0 for one that is not there or has no frame
int convert_room_sprite(const Convert *convert, StatementWord word, ConvertSprite *sprite);
// the image of the sprite `sprite` as a line after the blanks `blanks`
void convert_room_image_put(const Convert *convert, const ConvertSprite *sprite, const char *blanks);
// The color `color` of GameMaker, which has the red in its low byte, as `#rrggbb`, or as `#aarrggbb` with `alpha`
void convert_room_color_put(const Convert *convert, const char *key, double color, int alpha);
// whether the way back writes the number `back` of the key `key` as the word that the object at `at` has. `real` is 1
// for a number that always has a point
int convert_same(const Convert *convert, unsigned int at, const char *key, double back, int real);
// The word of the key `key` of the object at `at` as a property after `blanks` blanks, where convert_same gives 0. The
// way back takes it where its number is next to that of the map
void convert_kept_put(const Convert *convert, unsigned int at, unsigned int blanks, const char *key, double back,
                      int real);
// the number `number` with the six digits that a save of Tiled keeps
double convert_six(double number);
// whether the object at `at` has other members than its record, and thus goes along whole (map_carry.h)
int convert_plain(const Convert *convert, unsigned int at);
// the first word of the statement of the object at `at`
StatementWord convert_first_word(const Convert *convert, unsigned int at);
// The id `word` of the sprite `sprite` with the name that it belongs to, where the room has no name for it. They are
// properties after `blanks` blanks
void convert_image_id_put(const Convert *convert, StatementWord word, const ConvertSprite *sprite, unsigned int blanks);
// a property of the name `name` with the number `number`, where it is not 1
void convert_room_scale_put(const Convert *convert, const char *name, double number);
// whether the text of the room gives the word `word`, and not a default of the ruleset
int convert_given(const Convert *convert, StatementWord word);
// The words of the object at `at` that Tiled has no word for, as properties (map_carry.h). `skip` and `things` are
// those of map_carry.h. The answer is their count, and with 0 for `blanks` they only count
unsigned int convert_carry_put(const Convert *convert, unsigned int at, unsigned int blanks, const char *const *skip,
                               const char *const *things);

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

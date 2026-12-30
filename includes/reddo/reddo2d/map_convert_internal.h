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

// A conversion: its caller, the tree with its ruleset, and the output with its notes. Then come the tilesets with their
// count. `grid` is the size of a tile of the map, `columns` and `rows` are those of a room, and `layer` and `object`
// are the next numbers of each. `gids` and `seen` have a place for each tile of a layer. `seen` is the count of the
// tiles that a pass met there.
//
// `carried` is 1 for a room, whose other members go along as properties (map_carry.h). Then come the sprites of its
// assets with the gid of the first one, and its creation order, each in the order of the names. `unordered` is 1 for a
// room with instances and an empty creation order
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
    int carried;
    ConvertSprite *sprites;
    unsigned int sprites_count;
    unsigned int sprites_first;
    ConvertOrder *orders;
    unsigned int orders_count;
    int unordered;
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

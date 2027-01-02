// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room_internal.h: what the parts of the way back to GameMaker share (map_room.h).
//
// The walk over the map, the layers and the creation order are in map_room.c. The layers of tiles and the backgrounds
// are in map_room_tiles.c, and the instances and the assets in map_room_thing.c
#ifndef REDDO2D_MAP_ROOM_INTERNAL_H
#define REDDO2D_MAP_ROOM_INTERNAL_H
#include "map.h"
#include "map_carry.h"
#include "map_room.h"
#include "map_words.h"

// the layers of a room at most, as a room can have more than a game shows
#define ROOM_LAYERS 1024u
// the space between the depths of two layers
#define ROOM_DEPTH_STEP 100

// A tileset of the map: its first gid and its name
typedef struct
{
    unsigned int first;
    StatementWord name;
} RoomTileset;

// A tile with an image of its own: its gid, its sprite, and the size and the origin of that
typedef struct
{
    unsigned int gid;
    StatementWord name;
    MapSprite sprite;
} RoomImage;

// A place in the creation order. `place` is its number, and `each` its place in the walk. It has a line of its own, or
// the name of an instance with the path of its room. An empty name is one from `id`
typedef struct
{
    unsigned int place;
    unsigned int each;
    unsigned int id;
    StatementWord name;
    StatementWord path;
    StatementWord line;
} RoomOrder;

// A room: its caller, its output, and the map. A layer has the place of its line, and `holders` has the place of the
// group that holds it in the same table. `names` has the name of each thing that is out, with their count in `named`.
//
// `shift_x` and `shift_y` are the offsets of the groups around the layer, and in a layer of objects its own too. A room
// has no offset for a folder, and none for such a layer.
//
// `properties` is the place of the properties of the map, REDDO2D_NONE for none. `carried` is 1 for a map that comes
// from a room, and `old` is 1 for one of GameMaker 2.0. `grounded` is 1 after the background with the color of the map
typedef struct
{
    const Reddo2dMapRoomCfg *args;
    VerbaLinea *out;
    RoomTileset tilesets[MAP_CARRY_TILESETS];
    unsigned int tilesets_count;
    unsigned int layers[ROOM_LAYERS];
    unsigned int holders[ROOM_LAYERS];
    unsigned int layers_count;
    unsigned int objects;
    RoomImage *images;
    unsigned int images_count;
    RoomOrder *orders;
    unsigned int orders_count;
    unsigned int orders_room;
    double columns;
    double rows;
    double width;
    double height;
    StatementWord color;
    StatementWord *names;
    unsigned int named;
    double depth;
    double shift_x;
    double shift_y;
    unsigned int properties;
    StatementWord format;
    int carried;
    int old;
    int packed;
    int grounded;
} Room;

// A statement of the map text: its words, the place of its line, and that of the next one. `body` is 1 for a body
typedef struct
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count;
    unsigned int at;
    unsigned int next;
    int body;
    int row;
} RoomStatement;

// The statement at `at` into `statement`. An empty line and a comment have no words. A line of tiles has `row` 1. The
// answer is REDDO2D_READ, or a refusal of the split
unsigned int room_statement(const Room *room, unsigned int at, RoomStatement *statement);
// Whether the first word of `statement` is that of the code `word`. Each code here is a MAP_WORD_* (map_words.h)
int room_is(const RoomStatement *statement, unsigned int word);
// the value of the key with the code `key` of `statement`, empty for none
StatementWord room_value(const RoomStatement *statement, unsigned int key);
// the number of that key, `other` for none
double room_number(const RoomStatement *statement, unsigned int key, double other);
// a note of the line at `at` onto the notes
void room_noted(const Room *room, unsigned int at, const char *text);

// The text `text` of the map in quotes, with `_` and the text `part` after it where that is not empty
void room_part_put(const Room *room, StatementWord text, StatementWord part);
void room_text_put(const Room *room, StatementWord text);
void room_number_put(const Room *room, unsigned int key, double number);
// the word of the code `word` after a blank, and then that of a truth for the second call
void room_word_put(const Room *room, unsigned int word);
void room_truth_put(const Room *room, unsigned int key, int truth);
// The start of the statement with the word of the code `word` at the depth `depth`, and the end of its body
void room_begun(const Room *room, unsigned int depth, unsigned int word);
void room_end_put(const Room *room, unsigned int depth);
// The sprite of the image at `path`. An image of a project of GameMaker is in the folder of its sprite, and another one
// has the name of its file
StatementWord room_sprite(StatementWord path);
// The color `text` as `#rrggbb` or `#aarrggbb` in the number of GameMaker, whose low byte is the red, `other` for a
// text that is no color
double room_color(StatementWord text, double other);

// the place of the first property of the statement `statement`, REDDO2D_NONE for none
unsigned int room_properties(const Room *room, const RoomStatement *statement);
// The next property from the place `next` on into `statement`, with its key where it comes from a room. The place after
// it goes into `next`. 1, or 0 after the last one
int room_property_next(const Room *room, unsigned int *next, RoomStatement *statement, StatementWord *key);
// The word of the property `gamemaker.<key>` among those at `from`, with EMBED_NULL for its text where there is none
StatementWord room_carried(const Room *room, unsigned int from, unsigned int key);
// the number of that property, `other` for none
double room_carried_number(const Room *room, unsigned int from, unsigned int key, double other);
// The other properties among those at `from` that come from a room as words of its statement. `skip` is the
// table of the keys that go out another way. A property of Tiled gets the note `note`, EMBED_NULL for none
void room_words_put(const Room *room, unsigned int from, unsigned int skip, const char *note);
// the lines of a body among the properties at `from`: their count. With `write` they go out
unsigned int room_body_put(const Room *room, unsigned int from, int write);
// The number `number` of the key `key`. A property among those at `from` has the word of the room. It goes out where it
// is next to the number, within the part 0.00001 of `size`
void room_kept_put(const Room *room, unsigned int from, unsigned int key, double number, double size, int real);

// What Tiled has now for an object with other members than its record: its name, its place, and whether it shows.
// `far` is the size of the numbers there. A layer has no `place`
typedef struct
{
    StatementWord name;
    const MapPlace *place;
    double far;
    int visible;
} RoomSeen;

// The object of the word `word` whose own words are among the properties at `from`, with its body. The number of a word
// that Tiled changed goes out, and each other word is as it was. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
unsigned int room_plain_put(const Room *room, StatementWord word, unsigned int from, const RoomSeen *seen);

// The keys of the layer `statement` as the start of the statement with the code `word`, with no line end.
// MAP_WORD_NULL is the word that the layer had in its room
void room_layer_begun(Room *room, const RoomStatement *statement, unsigned int word, StatementWord part);
// the offset of the layer `statement` as its place
void room_offset_put(const Room *room, const RoomStatement *statement);
// the words of the layer `statement` that come from a room, and its line end with its body
void room_layer_words_put(const Room *room, const RoomStatement *statement, unsigned int skip);

// The layer of tiles `statement`, a layer of the room for each tileset that it has. The answer is REDDO2D_READ, or a
// refusal
unsigned int room_tiles_put(Room *room, const RoomStatement *statement);
// The background `statement` with its sprite. The answer is REDDO2D_READ, or a refusal
unsigned int room_image_put(Room *room, const RoomStatement *statement);
// The objects of the group `statement` as layers of instances and of assets. With `order` the instances go into the
// creation order alone. The answer is REDDO2D_READ, or a refusal
unsigned int room_group_put(Room *room, const RoomStatement *statement, int order);

#endif

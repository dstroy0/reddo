// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker_internal.h: a map of RPG Maker on its way to a map for a game. One of three readers fills it.
// That of the JSON files takes MV and MZ (map_convert_rpgmaker_json.c), and that of the Ruby files takes XP and VX Ace
// (map_convert_rpgmaker_ruby.c). The third takes 2000 and 2003 (map_convert_rpgmaker_lcf.c). The rest is the same for
// all (map_convert_rpgmaker.c)
#ifndef REDDO2D_MAP_CONVERT_RPGMAKER_INTERNAL_H
#define REDDO2D_MAP_CONVERT_RPGMAKER_INTERNAL_H
#include "atlas_convert_internal.h"
#include "rpgmaker_tiles.h"

// the bytes of the path of an image at most, its end among them
#define RPG_PATH 512u
// the layers of the data of a map: the tiles, the shadows and the regions
#define RPG_DATA 6u
#define RPG_SHADOWS 4u
#define RPG_REGIONS 5u
// a number of a map or of a tileset at most
#define RPG_NUMBER 0xffffffffu

// What the tiles of a map are: those of MV, MZ and VX Ace, those of XP, or those of 2000 and 2003
#define RPG_FORM_AUTOTILES 0u
#define RPG_FORM_XP 1u
#define RPG_FORM_CHIPSET 2u

// The flags of a tile: its closed sides, over the characters, a ladder, a bush, a counter and a floor that hurts. The
// tag of its terrain is in the bits from RPG_FLAG_TERRAIN up. The reader of XP gives its tiles the same bits
#define RPG_FLAG_SIDES 0x0fu
#define RPG_FLAG_OVER 0x10u
#define RPG_FLAG_KINDS 0x1e0u
#define RPG_FLAG_BUSH 0x40u
#define RPG_FLAG_COUNTER 0x80u
// The priority of a tile of XP, 1 to 5, in the bits from RPG_FLAG_PRIORITY up. A tile with one draws among the events
#define RPG_FLAG_PRIORITY 20u
#define RPG_PRIORITIES 5u
// The marks that stop a vehicle: a boat, a ship, and an airship that comes down
#define RPG_FLAG_BOAT 0x200u
#define RPG_FLAG_SHIP 0x400u
#define RPG_FLAG_LANDING 0x800u
// What a cell tells of the vehicles. The reader of 2000 and 2003 puts these bits over the terrain of the cell, from the
// bit RPG_VEHICLES_AT up
#define RPG_NO_BOAT 1u
#define RPG_NO_SHIP 2u
#define RPG_NO_LANDING 4u
#define RPG_NO_AIRSHIP 8u
#define RPG_VEHICLES_AT 16u
#define RPG_FLAG_TERRAIN 12u

// The map on its way: its numbers, then its data, the flags of its tiles, and the place plus 1 of each key in the
// image. `levels` is the count of its layers of tiles, and `kinds` are the marks that the game reads in each of
// them. `vx` is 1 for a map of VX, whose tables have a column of their own, and `time` is that of a picture of its
// water in milliseconds. `paths` are the images of its tileset, empty for none. For XP, `pictures` are those of each
// autotile, and `small` is 1 for one that is a tile alone. The image has `tiles` tiles
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    unsigned int form;
    unsigned int width;
    unsigned int height;
    unsigned int tileset;
    unsigned int scroll;
    unsigned int side;
    unsigned int levels;
    unsigned int kinds[RPG_SHADOWS];
    unsigned int vx;
    unsigned int time;
    unsigned int cyclic;
    const char *regions;
    embed_u32 *data;
    embed_u32 *flags;
    embed_u32 *slots;
    unsigned int tiles;
    unsigned int pictures[RPGMAKER_XP_AUTOTILES];
    unsigned int small[RPGMAKER_XP_AUTOTILES];
    char paths[RPGMAKER_IMAGES][RPG_PATH];
} RpgMap;

// `word` as a whole number from 0 to `most`, or 0
unsigned int rpg_whole(StatementWord word, unsigned int most);
// the value of the member `member` in the pairs of the statement of the walk from the word `from`, or `value`
unsigned int rpg_member(const AtlasWalk *walk, unsigned int from, const char *member, unsigned int value);
// The word `word` as the place of an event, which can be off the map at a side below 0, or `value` for no number
int rpg_cell(StatementWord word, int value);
// the same for the member `member` in the pairs of the statement of the walk from the word `from`
int rpg_cell_member(const AtlasWalk *walk, unsigned int from, const char *member, int value);
// The numbers of the body of the walk into the `count` numbers at `numbers`. A number of 16 bits below 0 gives its bits
void rpg_numbers(AtlasWalk *walk, embed_u32 *numbers, embed_word count);
// The image `name` in the folder `folder` with the end `end` into `path`, a path from the folder of the map. 1, or 0
// past its bound
int rpg_path(const char *folder, StatementWord name, const char *end, char *path);
// The file `name` of the folder of the map into `bytes`, for the caller to give back. 1, or 0 for no such file
int rpg_loaded(const RpgMap *map, const char *name, char **bytes, unsigned int *length);
// an event as an object with its number, its name and its cell
void rpg_object_put(const RpgMap *map, unsigned int number, StatementWord name, int column, int row, VerbaLinea *out);

// Each reader has these three. The first reads the numbers of the map, and its data where the map has a table for them.
// The second reads the tileset. Its answer is REDDO2D_READ, REDDO2D_NO_IMAGE for one that is not there, or a refusal.
// The third puts each event of the map
void rpg_json_map_read(RpgMap *map);
unsigned int rpg_json_tileset_read(RpgMap *map);
void rpg_json_events_put(const RpgMap *map, VerbaLinea *out);
void rpg_ruby_map_read(RpgMap *map);
unsigned int rpg_ruby_tileset_read(RpgMap *map);
void rpg_ruby_events_put(const RpgMap *map, VerbaLinea *out);
void rpg_lcf_map_read(RpgMap *map);
unsigned int rpg_lcf_tileset_read(RpgMap *map);
void rpg_lcf_events_put(const RpgMap *map, VerbaLinea *out);

#endif

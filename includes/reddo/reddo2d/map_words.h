// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_words.h: the words that the conversions between maps look for, by their codes. The ruleset map_words.rrs has the
// words, and the code has the numbers alone.
//
// The words last as long as the program. Each thread can ask for one at any time
#ifndef REDDO2D_MAP_WORDS_H
#define REDDO2D_MAP_WORDS_H
#include "statement.h"

// The codes of the words in the first table
#define MAP_WORD_NULL 0u
#define MAP_WORD_NAME 1u
#define MAP_WORD_FILE 2u
#define MAP_WORD_LEVEL 3u
#define MAP_WORD_DEFS 4u
#define MAP_WORD_LAYERS 5u
#define MAP_WORD_TILESETS 6u
#define MAP_WORD_IDENTIFIER 7u
#define MAP_WORD_UID 8u
#define MAP_WORD_LAYER_DEF_UID 9u
#define MAP_WORD_GRID_SIZE 10u
#define MAP_WORD_INT_GRID_VALUES 11u
#define MAP_WORD_VALUE 12u
#define MAP_WORD_COLOR 13u
#define MAP_WORD_IMAGE 14u
#define MAP_WORD_IMAGEWIDTH 15u
#define MAP_WORD_IMAGEHEIGHT 16u
#define MAP_WORD_ROWS 17u
#define MAP_WORD_COLUMNS 18u
#define MAP_WORD_PARALLAX_FACTOR_X 19u
#define MAP_WORD_PARALLAX_FACTOR_Y 20u
#define MAP_WORD_BG_REL_PATH 21u
#define MAP_WORD_BACKGROUND_PLACE 22u
#define MAP_WORD_SCALE 23u
#define MAP_WORD_CROP_RECT 24u
#define MAP_WORD_TOP_LEFT_PX 25u
#define MAP_WORD_EXTERNAL_REL_PATH 26u
#define MAP_WORD_FIELD_INSTANCES 27u
#define MAP_WORD_ENTITIES 28u
#define MAP_WORD_PIVOT_X 29u
#define MAP_WORD_PIVOT_Y 30u
#define MAP_WORD_TYPE 31u
#define MAP_WORD_TYPE_ENTITIES 32u
#define MAP_WORD_TYPE_TILES 33u
#define MAP_WORD_OBJECTS 34u
#define MAP_WORD_TILES 35u
#define MAP_WORD_AUTOTILES 36u
#define MAP_WORD_DATA 37u
#define MAP_WORD_TILESET 38u
#define MAP_WORD_AT 39u
#define MAP_WORD_FLIP 40u
#define MAP_WORD_TILE 41u
#define MAP_WORD_PIVOT 42u
#define MAP_WORD_FIELDS 43u
#define MAP_WORD_IID 44u
#define MAP_WORD_VISIBLE 45u
#define MAP_WORD_PX 46u
#define MAP_WORD_SRC 47u
#define MAP_WORD_F 48u
#define MAP_WORD_T 49u
#define MAP_WORD_D 50u
#define MAP_WORD_A 51u
#define MAP_WORD_COORD_ID 52u
#define MAP_WORD_TILE_ID 53u
#define MAP_WORD_CELL 54u
#define MAP_WORD_WIDTH 55u
#define MAP_WORD_HEIGHT 56u
#define MAP_WORD_WORLD_X 57u
#define MAP_WORD_WORLD_Y 58u
#define MAP_WORD_OWN_PIVOT 59u
#define MAP_WORD_TAGS 60u
#define MAP_WORD_OWN_TILE 61u
#define MAP_WORD_DEF_UID 62u
#define MAP_WORD_OWN_IDENTIFIER 63u
#define MAP_WORD_OWN_VALUE 64u
#define MAP_WORD_EDITOR_VALUES 65u
#define MAP_WORD_PARAMS 66u
#define MAP_WORD_ARRAY 67u
#define MAP_WORD_MAP 68u
#define MAP_WORD_LAYER 69u
#define MAP_WORD_OBJECTGROUP 70u
#define MAP_WORD_IMAGELAYER 71u
#define MAP_WORD_GROUP 72u
#define MAP_WORD_OBJECT 73u
#define MAP_WORD_ITEM 74u
#define MAP_WORD_PROPERTIES 75u
#define MAP_WORD_PROPERTY 76u
#define MAP_WORD_END 77u
#define MAP_WORD_DOCTYPE 78u
#define MAP_WORD_VERSION 79u
#define MAP_WORD_ORIENTATION 80u
#define MAP_WORD_RENDERORDER 81u
#define MAP_WORD_INFINITE 82u
#define MAP_WORD_TILEWIDTH 83u
#define MAP_WORD_TILEHEIGHT 84u
#define MAP_WORD_FIRSTGID 85u
#define MAP_WORD_CLASS 86u
#define MAP_WORD_SPACING 87u
#define MAP_WORD_MARGIN 88u
#define MAP_WORD_TILECOUNT 89u
#define MAP_WORD_SOURCE 90u
#define MAP_WORD_ID 91u
#define MAP_WORD_GID 92u
#define MAP_WORD_X 93u
#define MAP_WORD_Y 94u
#define MAP_WORD_ROTATION 95u
#define MAP_WORD_PARALLAXX 96u
#define MAP_WORD_PARALLAXY 97u
#define MAP_WORD_OFFSETX 98u
#define MAP_WORD_OFFSETY 99u
#define MAP_WORD_OPACITY 100u
#define MAP_WORD_ENCODING 101u
#define MAP_WORD_BACKGROUNDCOLOR 102u
#define MAP_WORD_TINTCOLOR 103u
#define MAP_WORD_REPEATX 104u
#define MAP_WORD_REPEATY 105u
#define MAP_WORD_PROPERTYTYPE 106u
#define MAP_WORD_POINTS 107u
#define MAP_WORD_TEXT 108u
#define MAP_WORD_TEMPLATE 109u
#define MAP_WORD_OBJECTALIGNMENT 110u
#define MAP_WORD_MAP_VERSION 111u
#define MAP_WORD_RIGHT_DOWN 112u
#define MAP_WORD_ORTHOGONAL 113u
#define MAP_WORD_CSV 114u
#define MAP_WORD_PART 115u
#define MAP_WORD_VALUES 116u
#define MAP_WORD_BACKGROUND 117u
#define MAP_WORD_ENTITY_IID 118u
#define MAP_WORD_PNG 119u
#define MAP_WORD_ASSETLAYER 120u
#define MAP_WORD_LAYERFOLDER 121u
#define MAP_WORD_GRAPHIC 122u
#define MAP_WORD_ORDER 123u
#define MAP_WORD_VIEW 124u
#define MAP_WORD_DATA_PACKED 125u
#define MAP_WORD_DEPTH 126u
#define MAP_WORD_SCALEX 127u
#define MAP_WORD_SCALEY 128u
#define MAP_WORD_SCALE_X 129u
#define MAP_WORD_SCALE_Y 130u
#define MAP_WORD_SHOWN_NAME 131u
#define MAP_WORD_COLOUR 132u
#define MAP_WORD_INSTANCES 133u
#define MAP_WORD_ASSETS 134u
#define MAP_WORD_HTILED 135u
#define MAP_WORD_VTILED 136u
#define MAP_WORD_STRETCH 137u
#define MAP_WORD_USERDEFINED_DEPTH 138u
#define MAP_WORD_PARENT 139u
#define MAP_WORD_CLEAR_VIEW 140u
#define MAP_WORD_PATH 141u
#define MAP_WORD_W 142u
#define MAP_WORD_H 143u
#define MAP_WORD_FRAMES 144u
#define MAP_WORD_XORIG 145u
#define MAP_WORD_YORIG 146u
#define MAP_WORD_SEQUENCE_X 147u
#define MAP_WORD_SEQUENCE_Y 148u
#define MAP_WORD_TILEHSEP 149u
#define MAP_WORD_TILEVSEP 150u
#define MAP_WORD_TILEXOFF 151u
#define MAP_WORD_TILEYOFF 152u
#define MAP_WORD_RESOURCE_PATH 153u
#define MAP_WORD_SPRITES 154u
#define MAP_WORD_TILESETS_FOLDER 155u
#define MAP_WORD_OBJECTS_FOLDER 156u
#define MAP_WORD_YY 157u
#define MAP_WORD_NO_ID 158u
#define MAP_WORD_GAMEMAKER2024 159u
#define MAP_WORD_GAMEMAKER2 160u
#define MAP_WORD_GAMEMAKER2_3 161u
#define MAP_WORD_INSTANCE_START 162u
#define MAP_WORD_ASSET_START 163u
#define MAP_WORD_SPRITES_NAME 164u
#define MAP_WORD_CARRIED 165u
#define MAP_WORD_BODY 166u
#define MAP_WORD_BLANK 167u
#define MAP_WORD_ORDER_PLACE 168u
#define MAP_WORD_LINE 169u
#define MAP_WORD_FORMAT 170u
#define MAP_WORD_SIZE 171u
#define MAP_WORD_GROUND 172u
#define MAP_WORD_ASSET 173u
#define MAP_WORD_EMPTY 174u
#define MAP_WORD_TURNED 175u
#define MAP_WORD_ORDER_PATH 176u
#define MAP_WORD_IMAGE_NAME 177u
#define MAP_WORD_OBJECT_TYPE 178u
#define MAP_WORD_ORIGIN_X 179u
#define MAP_WORD_ORIGIN_Y 180u
#define MAP_WORD_TILED 181u
#define MAP_WORD_TILED_TEXT 182u
#define MAP_WORD_FLIP_ACROSS 183u
#define MAP_WORD_FLIP_DOWN 184u
#define MAP_WORD_FLIP_DIAGONAL 185u
#define MAP_WORD_TYPE_OBJECT 186u
#define MAP_WORD_TYPE_IMAGE 187u
#define MAP_WORDS 188u
// the end of the words

// The codes of the tables. The first one has the words above, and each other one is a list of words
#define MAP_WORDS_WORD 0u
#define MAP_WORDS_TYPE 1u
#define MAP_WORDS_EDITOR 2u
#define MAP_WORDS_WHOLE 3u
#define MAP_WORDS_LEVEL_COLOR 4u
#define MAP_WORDS_TILE_MEMBERS 5u
#define MAP_WORDS_ENTITY_MEMBERS 6u
#define MAP_WORDS_THINGS 7u
#define MAP_WORDS_ROOM 8u
#define MAP_WORDS_INSTANCE 9u
#define MAP_WORDS_ASSET 10u
#define MAP_WORDS_ASSET_BARE 11u
#define MAP_WORDS_LAYER_THINGS 12u
#define MAP_WORDS_LAYER_TILES 13u
#define MAP_WORDS_LAYER_IMAGE 14u
#define MAP_WORDS_LAYER_BARE 15u
#define MAP_WORDS_LAYER_GROUND 16u
#define MAP_WORDS_LAYER_WHOLE 17u
#define MAP_WORDS_BACK_ROOM 18u
#define MAP_WORDS_BACK_FOLDER 19u
#define MAP_WORDS_BACK_THING 20u
#define MAP_WORDS_BACK_THINGS 21u
#define MAP_WORDS_BACK_TILES 22u
#define MAP_WORDS_BACK_IMAGE 23u
#define MAP_WORDS_BACK_BARE 24u
#define MAP_WORDS_KNOWN_MAP 25u
#define MAP_WORDS_KNOWN_LAYER 26u
#define MAP_WORDS_KNOWN_OBJECT 27u
#define MAP_WORDS_PROPERTY 28u
#define MAP_WORDS_SHAPE 29u
#define MAP_WORDS_LINE 30u
#define MAP_WORDS_ALIGN 31u
#define MAP_WORDS_TABLES 32u
// the end of the tables

// 1 where the program has the words, or 0 for a ruleset that does not read or that has another count of them
int map_words_ready(void);
// the word of the code `code`, a MAP_WORD_*, empty for a program with no words
const char *map_word_at(unsigned int code);
// the words of the table `table`, a MAP_WORDS_*. MAP_WORDS_TABLES is a table with no word
const StatementWords *map_words(unsigned int table);
// the code of the word `word` in the table `table`, REDDO2D_NONE for one that is not there
unsigned int map_words_code(unsigned int table, StatementWord word);

#endif

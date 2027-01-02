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
#define MAP_WORD_LEVEL 2u
#define MAP_WORD_DEFS 3u
#define MAP_WORD_LAYERS 4u
#define MAP_WORD_TILESETS 5u
#define MAP_WORD_IDENTIFIER 6u
#define MAP_WORD_UID 7u
#define MAP_WORD_LAYER_DEF_UID 8u
#define MAP_WORD_GRID_SIZE 9u
#define MAP_WORD_INT_GRID_VALUES 10u
#define MAP_WORD_VALUE 11u
#define MAP_WORD_COLOR 12u
#define MAP_WORD_IMAGE 13u
#define MAP_WORD_IMAGEWIDTH 14u
#define MAP_WORD_IMAGEHEIGHT 15u
#define MAP_WORD_ROWS 16u
#define MAP_WORD_COLUMNS 17u
#define MAP_WORD_PARALLAX_FACTOR_X 18u
#define MAP_WORD_PARALLAX_FACTOR_Y 19u
#define MAP_WORD_BG_REL_PATH 20u
#define MAP_WORD_BACKGROUND_PLACE 21u
#define MAP_WORD_SCALE 22u
#define MAP_WORD_CROP_RECT 23u
#define MAP_WORD_TOP_LEFT_PX 24u
#define MAP_WORD_EXTERNAL_REL_PATH 25u
#define MAP_WORD_FIELD_INSTANCES 26u
#define MAP_WORD_ENTITIES 27u
#define MAP_WORD_PIVOT_X 28u
#define MAP_WORD_PIVOT_Y 29u
#define MAP_WORD_TYPE 30u
#define MAP_WORD_TYPE_ENTITIES 31u
#define MAP_WORD_TYPE_TILES 32u
#define MAP_WORD_OBJECTS 33u
#define MAP_WORD_TILES 34u
#define MAP_WORD_AUTOTILES 35u
#define MAP_WORD_DATA 36u
#define MAP_WORD_TILESET 37u
#define MAP_WORD_AT 38u
#define MAP_WORD_FLIP 39u
#define MAP_WORD_TILE 40u
#define MAP_WORD_PIVOT 41u
#define MAP_WORD_FIELDS 42u
#define MAP_WORD_IID 43u
#define MAP_WORD_VISIBLE 44u
#define MAP_WORD_PX 45u
#define MAP_WORD_SRC 46u
#define MAP_WORD_F 47u
#define MAP_WORD_T 48u
#define MAP_WORD_D 49u
#define MAP_WORD_A 50u
#define MAP_WORD_COORD_ID 51u
#define MAP_WORD_TILE_ID 52u
#define MAP_WORD_CELL 53u
#define MAP_WORD_WIDTH 54u
#define MAP_WORD_HEIGHT 55u
#define MAP_WORD_WORLD_X 56u
#define MAP_WORD_WORLD_Y 57u
#define MAP_WORD_OWN_PIVOT 58u
#define MAP_WORD_TAGS 59u
#define MAP_WORD_OWN_TILE 60u
#define MAP_WORD_DEF_UID 61u
#define MAP_WORD_OWN_IDENTIFIER 62u
#define MAP_WORD_OWN_VALUE 63u
#define MAP_WORD_EDITOR_VALUES 64u
#define MAP_WORD_PARAMS 65u
#define MAP_WORD_ARRAY 66u
#define MAP_WORD_MAP 67u
#define MAP_WORD_LAYER 68u
#define MAP_WORD_OBJECTGROUP 69u
#define MAP_WORD_IMAGELAYER 70u
#define MAP_WORD_GROUP 71u
#define MAP_WORD_OBJECT 72u
#define MAP_WORD_ITEM 73u
#define MAP_WORD_PROPERTIES 74u
#define MAP_WORD_PROPERTY 75u
#define MAP_WORD_END 76u
#define MAP_WORD_DOCTYPE 77u
#define MAP_WORD_VERSION 78u
#define MAP_WORD_ORIENTATION 79u
#define MAP_WORD_RENDERORDER 80u
#define MAP_WORD_INFINITE 81u
#define MAP_WORD_TILEWIDTH 82u
#define MAP_WORD_TILEHEIGHT 83u
#define MAP_WORD_FIRSTGID 84u
#define MAP_WORD_CLASS 85u
#define MAP_WORD_SPACING 86u
#define MAP_WORD_MARGIN 87u
#define MAP_WORD_TILECOUNT 88u
#define MAP_WORD_SOURCE 89u
#define MAP_WORD_ID 90u
#define MAP_WORD_GID 91u
#define MAP_WORD_X 92u
#define MAP_WORD_Y 93u
#define MAP_WORD_ROTATION 94u
#define MAP_WORD_PARALLAXX 95u
#define MAP_WORD_PARALLAXY 96u
#define MAP_WORD_OFFSETX 97u
#define MAP_WORD_OFFSETY 98u
#define MAP_WORD_OPACITY 99u
#define MAP_WORD_ENCODING 100u
#define MAP_WORD_BACKGROUNDCOLOR 101u
#define MAP_WORD_TINTCOLOR 102u
#define MAP_WORD_REPEATX 103u
#define MAP_WORD_REPEATY 104u
#define MAP_WORD_PROPERTYTYPE 105u
#define MAP_WORD_POINTS 106u
#define MAP_WORD_TEXT 107u
#define MAP_WORD_TEMPLATE 108u
#define MAP_WORD_OBJECTALIGNMENT 109u
#define MAP_WORD_MAP_VERSION 110u
#define MAP_WORD_RIGHT_DOWN 111u
#define MAP_WORD_ORTHOGONAL 112u
#define MAP_WORD_CSV 113u
#define MAP_WORD_PART 114u
#define MAP_WORD_VALUES 115u
#define MAP_WORD_BACKGROUND 116u
#define MAP_WORD_ENTITY_IID 117u
#define MAP_WORD_PNG 118u
#define MAP_WORD_ASSETLAYER 119u
#define MAP_WORD_LAYERFOLDER 120u
#define MAP_WORD_GRAPHIC 121u
#define MAP_WORD_ORDER 122u
#define MAP_WORD_VIEW 123u
#define MAP_WORD_DATA_PACKED 124u
#define MAP_WORD_DEPTH 125u
#define MAP_WORD_SCALEX 126u
#define MAP_WORD_SCALEY 127u
#define MAP_WORD_SCALE_X 128u
#define MAP_WORD_SCALE_Y 129u
#define MAP_WORD_SHOWN_NAME 130u
#define MAP_WORD_COLOUR 131u
#define MAP_WORD_INSTANCES 132u
#define MAP_WORD_ASSETS 133u
#define MAP_WORD_HTILED 134u
#define MAP_WORD_VTILED 135u
#define MAP_WORD_STRETCH 136u
#define MAP_WORD_USERDEFINED_DEPTH 137u
#define MAP_WORD_PARENT 138u
#define MAP_WORD_CLEAR_VIEW 139u
#define MAP_WORD_PATH 140u
#define MAP_WORD_W 141u
#define MAP_WORD_H 142u
#define MAP_WORD_FRAMES 143u
#define MAP_WORD_XORIG 144u
#define MAP_WORD_YORIG 145u
#define MAP_WORD_SEQUENCE_X 146u
#define MAP_WORD_SEQUENCE_Y 147u
#define MAP_WORD_TILEHSEP 148u
#define MAP_WORD_TILEVSEP 149u
#define MAP_WORD_TILEXOFF 150u
#define MAP_WORD_TILEYOFF 151u
#define MAP_WORD_RESOURCE_PATH 152u
#define MAP_WORD_SPRITES 153u
#define MAP_WORD_TILESETS_FOLDER 154u
#define MAP_WORD_OBJECTS_FOLDER 155u
#define MAP_WORD_YY 156u
#define MAP_WORD_NO_ID 157u
#define MAP_WORD_GAMEMAKER2024 158u
#define MAP_WORD_GAMEMAKER2 159u
#define MAP_WORD_GAMEMAKER2_3 160u
#define MAP_WORD_INSTANCE_START 161u
#define MAP_WORD_ASSET_START 162u
#define MAP_WORD_SPRITES_NAME 163u
#define MAP_WORD_CARRIED 164u
#define MAP_WORD_BODY 165u
#define MAP_WORD_BLANK 166u
#define MAP_WORD_ORDER_PLACE 167u
#define MAP_WORD_LINE 168u
#define MAP_WORD_FORMAT 169u
#define MAP_WORD_SIZE 170u
#define MAP_WORD_GROUND 171u
#define MAP_WORD_ASSET 172u
#define MAP_WORD_EMPTY 173u
#define MAP_WORD_TURNED 174u
#define MAP_WORD_ORDER_PATH 175u
#define MAP_WORD_IMAGE_NAME 176u
#define MAP_WORD_OBJECT_TYPE 177u
#define MAP_WORD_ORIGIN_X 178u
#define MAP_WORD_ORIGIN_Y 179u
#define MAP_WORD_TILED 180u
#define MAP_WORD_TILED_TEXT 181u
#define MAP_WORD_FLIP_ACROSS 182u
#define MAP_WORD_FLIP_DOWN 183u
#define MAP_WORD_FLIP_DIAGONAL 184u
#define MAP_WORD_TYPE_OBJECT 185u
#define MAP_WORD_TYPE_IMAGE 186u
#define MAP_WORDS 187u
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

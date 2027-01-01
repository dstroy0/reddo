// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_words.h: the words of a `.game`, which its ruleset has (rulesets/game.rrs). The code has the number of each
// table and of each word, and the words themselves come from the ruleset. The program reads the ruleset once and keeps
// it
#ifndef REDDO2D_GAME_WORDS_H
#define REDDO2D_GAME_WORDS_H
#include "chain.h"
#include "statement.h"

// The tables of words, in the order of the ruleset, whose notes tell the order of the words of each
#define GAME_WORDS_STATEMENT 0u
#define GAME_WORDS_KEPT 1u
#define GAME_WORDS_OBJECT 2u
#define GAME_WORDS_INSTANCE 3u
#define GAME_WORDS_LIGHT 4u
#define GAME_WORDS_TILEMAP 5u
#define GAME_WORDS_DIALOG 6u
#define GAME_WORDS_STYLE 7u
#define GAME_WORDS_PLACE 8u
#define GAME_WORDS_CASTER 9u
#define GAME_WORDS_CASTING 10u
#define GAME_WORDS_MATERIAL 11u
#define GAME_WORDS_CROP 12u
#define GAME_WORDS_SNAPPING 13u
#define GAME_WORDS_FILTER 14u
#define GAME_WORDS_LIGHT_KIND 15u
#define GAME_WORDS_LAYER 16u
#define GAME_WORDS_OVERLAP 17u
#define GAME_WORDS_NORMALS 18u
#define GAME_WORDS_STYLE_MODE 19u
#define GAME_WORDS_CHANNEL 20u
#define GAME_WORDS_SORT_ORDER 21u
#define GAME_WORDS_CHUNK_BOUNDS 22u
#define GAME_WORDS_TILEMAP_MODE 23u
#define GAME_WORDS_VERB 24u
#define GAME_WORDS_VARIABLE 25u
#define GAME_WORDS_EVENT 26u
#define GAME_WORDS_STATE 27u
#define GAME_WORDS_EASE 28u
#define GAME_WORDS_ORIGIN 29u
#define GAME_WORDS_BLEND 30u
#define GAME_WORDS_WEATHER 31u
#define GAME_WORDS_WAY 32u
#define GAME_WORDS_FLOW 33u
#define GAME_WORDS_WINDOW_PLACE 34u
#define GAME_WORDS_WINDOW_SIDE 35u
#define GAME_WORDS_WINDOW_BACK 36u
#define GAME_WORDS_TARGET 37u
#define GAME_WORDS_FRONT 38u
#define GAME_WORDS_END 39u
#define GAME_WORDS_OPTION 40u
#define GAME_WORDS_DIALOG_KEY 41u
#define GAME_WORDS_FACING 42u
#define GAME_WORDS_TILE_FLAG 43u
#define GAME_WORDS_UNIT 44u
#define GAME_WORDS 45u

// the words of the table GAME_WORDS_OPTION
#define GAME_OPTION_VOLUME 0u
#define GAME_OPTION_PX 1u
#define GAME_OPTION_RELATIVE 2u
#define GAME_OPTION_CHILD 3u
#define GAME_OPTION_BONE 4u
#define GAME_OPTION_CONTACT 5u
#define GAME_OPTION_LOCAL 6u
#define GAME_OPTION_NONE 7u
#define GAME_OPTION_SKIP 8u
#define GAME_OPTION_NAME 9u
#define GAME_OPTION_FACE 10u
#define GAME_OPTION_POSITION 11u
#define GAME_OPTION_BACKGROUND 12u
#define GAME_OPTION_OF 13u
#define GAME_OPTION_TITLE 14u
#define GAME_OPTION_SKIN 15u
#define GAME_OPTION_PLUGIN 16u
#define GAME_OPTIONS 17u

// the keys of a blend style after its mode, by their place in the table GAME_WORDS_STYLE
#define GAME_STYLE_MASK 0u
#define GAME_STYLE_INVERTED 1u

// the texts of the line of an instance
#define INSTANCE_TEXT_NAME 0u
#define INSTANCE_TEXT_PARENT 1u

// the targets, by their place in the tables GAME_WORDS_TARGET and GAME_WORDS_FRONT
#define GAME_TARGETS 3u

// the rows of the verbs of a rule (game_rule.c)
#define GAME_VERBS 73u

// 1 where the program has the whole ruleset. With none, each table is empty, and a read of a game refuses its words
int game_words_ready(void);
// the words of the table `table`, a GAME_WORDS_*
const StatementWords *game_words(unsigned int table);
// the word at `code` of the table `table`
const char *game_word_at(unsigned int table, unsigned int code);
// whether `word` is the word at `code` of the table `table`
int game_word_is(StatementWord word, unsigned int table, unsigned int code);
// The keys of a statement, with their count into `count`. `table` is the table of their words, from GAME_WORDS_OBJECT
// to GAME_WORDS_STYLE. The table of a key of a word is a GAME_WORDS_*
const StatementKey *game_keys(unsigned int table, unsigned int *count);
// the rows of the verbs, GAME_VERBS of them in the order of their bytes
const Reddo2dVerbRow *game_verbs(void);
// the name of the key `key` of a dialog, which fills the bytes of the key of a rule
const char *game_dialog_key(unsigned int key);

#endif

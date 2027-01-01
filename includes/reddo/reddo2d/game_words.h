// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_words.h: the words of a `.game`, which its ruleset has (rulesets/game.rrs). The code has the number of each
// table and of each word, and the words themselves come from the ruleset. The program reads the ruleset once and keeps
// it
#ifndef REDDO2D_GAME_WORDS_H
#define REDDO2D_GAME_WORDS_H
#include "chain.h"
#include "rules_words.h"
#include "statement.h"

// The tables of words, in the order of the ruleset, whose notes tell the order of the words of each
#define GAME_WORDS_KEPT 0u
#define GAME_WORDS_CASTER 1u
#define GAME_WORDS_CASTING 2u
#define GAME_WORDS_MATERIAL 3u
#define GAME_WORDS_CROP 4u
#define GAME_WORDS_SNAPPING 5u
#define GAME_WORDS_FILTER 6u
#define GAME_WORDS_LIGHT_KIND 7u
#define GAME_WORDS_LAYER 8u
#define GAME_WORDS_OVERLAP 9u
#define GAME_WORDS_NORMALS 10u
#define GAME_WORDS_STYLE_MODE 11u
#define GAME_WORDS_CHANNEL 12u
#define GAME_WORDS_SORT_ORDER 13u
#define GAME_WORDS_CHUNK_BOUNDS 14u
#define GAME_WORDS_TILEMAP_MODE 15u
#define GAME_WORDS_VERB 16u
#define GAME_WORDS_VARIABLE 17u
#define GAME_WORDS_EVENT 18u
#define GAME_WORDS_STATE 19u
#define GAME_WORDS_EASE 20u
#define GAME_WORDS_ORIGIN 21u
#define GAME_WORDS_BLEND 22u
#define GAME_WORDS_WEATHER 23u
#define GAME_WORDS_WAY 24u
#define GAME_WORDS_FLOW 25u
#define GAME_WORDS_WINDOW_PLACE 26u
#define GAME_WORDS_WINDOW_SIDE 27u
#define GAME_WORDS_WINDOW_BACK 28u
#define GAME_WORDS_TARGET 29u
#define GAME_WORDS_FRONT 30u
#define GAME_WORDS_END 31u
#define GAME_WORDS_OPTION 32u
#define GAME_WORDS_DIALOG_KEY 33u
#define GAME_WORDS_FACING 34u
#define GAME_WORDS_TILE_FLAG 35u
#define GAME_WORDS_UNIT 36u
#define GAME_WORDS_TABLES 37u
// the first word of each statement, which its record has
#define GAME_WORDS_STATEMENT 37u
#define GAME_WORDS 38u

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

// the keys of a blend style after its mode, by their place among its keys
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
// the statement `statement`, a GAME_STATEMENT_*, as the ruleset has it. With no ruleset it has no key
const RulesRecord *game_record(unsigned int statement);
// The keys of the statement `statement`, with their count into `count`. The table of a key of a word is a GAME_WORDS_*
const StatementKey *game_keys(unsigned int statement, unsigned int *count);
// the rows of the verbs, GAME_VERBS of them in the order of their bytes
const Reddo2dVerbRow *game_verbs(void);
// the name of the key `key` of a dialog, which fills the bytes of the key of a rule
const char *game_dialog_key(unsigned int key);

#endif

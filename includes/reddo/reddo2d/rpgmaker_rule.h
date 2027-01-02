// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_rule.h: one record of the ruleset of the events put out as lines (rpgmaker_rule.c). The walk over the pages
// and their commands says where a record applies (rpgmaker_event.c)
#ifndef REDDO2D_RPGMAKER_RULE_H
#define REDDO2D_RPGMAKER_RULE_H
#include "json_text_internal.h"
#include "rpgmaker_event.h"
#include "text/regexp/regexp.h"

// the menus inside each other at most, and the bytes of the name of an object or of a cutscene, its end among them
#define RPG_MENUS 16u
#define RPG_NAME_BYTES 64u

// the parameters of a level, and the groups of keys that a struct points into: traits, effects and lessons
#define RPG_PARAMS 8u
#define RPG_TRAITS 0u
#define RPG_EFFECTS 1u
#define RPG_LESSONS 2u
#define RPG_RANGES 3u

// The groups of a pattern at most, the whole match among them
#define RPG_GROUPS 10u

// A pattern of the ruleset, ready to match: its record, and the work state that holds its parts
typedef struct
{
    Regexp regexp;
    unsigned int record;
    RegexpWorkState work_state;
} RpgPattern;

// An open menu: its number, and the choice that a cancel takes. That is -1 for a menu with no cancel, and -2 for one
// whose cancel takes no choice. `branched` is 1 where the menu has commands for its cancel
typedef struct
{
    unsigned int number;
    int cancel;
    int branched;
} RpgMenu;

// The place of the walk. `params` is the node that a path begins at, REDDO2D_NONE for none. `grouped` is 1 in a record
// with a pattern, and `group` then has the number of a mark of a text in its place. `who` is the object of the event,
// `actor` that of a step, and `scene` the cutscene.
//
// `order` is the place of the command in its list, from 1. `tileset` is the number of the tileset of the map.
//
// `place` is the index of the struct that a record of the database writes. `level` and `experience` are those of a
// level of a class, and `gear` is what an actor wears at the start. `first` and `past` are the keys of the struct in
// each group.
//
// `first_line` and `lines` are the texts of a message. `number` is that of an `each`. `later` takes the cutscenes that
// come after the one that the walk writes
typedef struct
{
    const Reddo2dRpgmakerEventCfg *args;
    const Reddo2dRules *rules;
    const JsonTree *tree;
    VerbaLinea *out;
    Reddo2dShadow later;
    unsigned int params;
    int grouped;
    StatementWord group[RPG_GROUPS];
    RpgPattern *patterns;
    unsigned int patterns_count;
    unsigned int event;
    unsigned int page;
    unsigned int tileset;
    unsigned int place;
    double level[RPG_PARAMS];
    double experience;
    unsigned int first[RPG_RANGES];
    unsigned int past[RPG_RANGES];
    int gear;
    unsigned int command;
    unsigned int order;
    unsigned int number;
    unsigned int first_line;
    unsigned int lines;
    unsigned int routes;
    int skips;
    char who[RPG_NAME_BYTES];
    char actor[RPG_NAME_BYTES];
    char scene[RPG_NAME_BYTES];
    RpgMenu menus[RPG_MENUS];
    unsigned int menus_open;
    unsigned int answer;
} RpgEvents;

// what the walk over one file holds: the ruleset with its cell, and the tree of the text
typedef struct
{
    Reddo2dRules rules;
    void *cell;
    JsonBuilt built;
} RpgWalk;

// The text of `args` as its tree, and the ruleset, into `events` and `walk`. The answer is REDDO2D_READ, or a refusal
// that leaves no cell (rpgmaker_event.c)
unsigned int rpg_events_begun(const Reddo2dRpgmakerEventCfg *args, RpgEvents *events, RpgWalk *walk);
// The cutscenes of the routes that run beside their events after the rest, and the cells given back: the answer
// (rpgmaker_event.c)
unsigned int rpg_events_ended(RpgEvents *events, RpgWalk *walk);
// The record `name` at the word `at` put out, or the one with no `at` for EMBED_NULL. The answer is 1, or 0 where the
// ruleset has no such record, or no line, no `nop` and no `err` of it applies
int rpg_record_put(RpgEvents *events, const char *name, const char *at);
// the same for a record at the number `at`
int rpg_number_put(RpgEvents *events, const char *name, unsigned int at);
// the row of `record` with the key `word`, EMBED_NULL for none
const Reddo2dRule *rpg_row_found(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord word);
// the word of the number `number` in the record `words` at `table`, EMBED_NULL for none
const char *rpg_table_word(const RpgEvents *events, const char *table, int number);
// the lines of the record `record` onto `out`, each with its line end
void rpg_rule_put(RpgEvents *events, const Reddo2dRuleRecord *record, VerbaLinea *out);
// a note of the thing `thing` at the command of the walk
void rpg_event_noted(RpgEvents *events, StatementWord thing);
// The patterns of the ruleset read, those of the records `text` and `plugin`. The answer is
// REDDO2D_READ, or a refusal that leaves no cell. The end gives the cell back
unsigned int rpg_patterns_begun(RpgEvents *events);
void rpg_patterns_ended(RpgEvents *events);
// Whether each part of the text `word` has a pattern among the records `name`. With `put`, the lines of each record go
// out too
int rpg_matched_put(RpgEvents *events, const char *name, StatementWord word, int put);
// The value at the path `path` from the node `at`, as `1.list` has it. An empty word is no value
StatementWord rpg_value(const RpgEvents *events, unsigned int at, StatementWord path);
// the same as a whole number, or `other` for no number
int rpg_value_whole(const RpgEvents *events, unsigned int at, const char *path, int other);
// the node at the member `member` of the node `at`, REDDO2D_NONE for none
unsigned int rpg_node(const RpgEvents *events, unsigned int at, const char *member);

#endif

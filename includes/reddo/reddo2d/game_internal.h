// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_internal.h: what the sources of the read of a game share. That is the state of the read, and the reads of
// the statements of the first walk. Then it is the reads of the lines that name an object, a light or a map. The
// sources of the game alone include this (game*.c)
#ifndef REDDO2D_GAME_INTERNAL_H
#define REDDO2D_GAME_INTERNAL_H
#include "game.h"
#include "game_words.h"
#include "statement.h"

// whether the line of `object` gives the value `value`
EMBED_INLINE int game_given(const Reddo2dObject *object, unsigned int value)
{
    return ((object->given[value / 32u] >> (value % 32u)) & 1u) != 0u;
}

// the blocks that are open at once inside a cutscene at most
#define GAME_BLOCKS 64u

// The state of the first walk: the game, the text of the file, the line, and whether the head came. Inside a cutscene
// it holds the place of that cutscene, and the steps whose blocks are open
typedef struct
{
    Reddo2dGame *game;
    const char *text;
    unsigned int line;
    int headed;
    unsigned int cutscene;
    unsigned int opened;
    unsigned int open[GAME_BLOCKS];
} GameRead;

// The statements of the top of a game. A line whose first word is none of them is a rule
#define GAME_STATEMENT_GAME 0u
#define GAME_STATEMENT_VIEW 1u
#define GAME_STATEMENT_SPEED 2u
#define GAME_STATEMENT_ATLAS 3u
#define GAME_STATEMENT_MAP 4u
#define GAME_STATEMENT_OBJECT 5u
#define GAME_STATEMENT_VARIABLE 6u
#define GAME_STATEMENT_INSTANCE 7u
#define GAME_STATEMENT_FONT 8u
#define GAME_STATEMENT_SOUND 9u
#define GAME_STATEMENT_LIGHT 10u
#define GAME_STATEMENT_LIGHT_POINT 11u
#define GAME_STATEMENT_BLEND_STYLE 12u
#define GAME_STATEMENT_CASTER_POINT 13u
#define GAME_STATEMENT_HDR_SCALE 14u
#define GAME_STATEMENT_LIGHT_SCALE 15u
#define GAME_STATEMENT_TILEMAP 16u
#define GAME_STATEMENT_CROP 17u
#define GAME_STATEMENT_SNAPPING 18u
#define GAME_STATEMENT_FILTER 19u
#define GAME_STATEMENT_GLOBAL 20u
#define GAME_STATEMENT_CUTSCENE 21u
#define GAME_STATEMENT_DIALOG 22u
#define GAME_STATEMENT_ARRAY 23u
#define GAME_STATEMENT_STRUCT 24u
#define GAME_STATEMENTS 25u

// the texts of the line of an object and of a light, in the order of their rows in the ruleset
#define GAME_OBJECT_TEXTS 6u
#define GAME_LIGHT_LAYERS 0u
#define GAME_LIGHT_RENDERING 1u
#define GAME_LIGHT_SPRITE 2u
#define GAME_LIGHT_COOKIE 3u
#define GAME_LIGHT_TEXTS 4u

// the words of the statements, in the order of their codes (game_words.c)
const StatementWords *game_statements(void);
// the words of the sources of the shape of a caster, in the order of REDDO2D_CASTER_* (game_words.c)
const StatementWords *game_casters(void);
// the keys of an object, of an instance, of a light and of a tilemap, each with their count into `count`
// (game_words.c)
const StatementKey *game_object_keys(unsigned int *count);
const StatementKey *game_instance_keys(unsigned int *count);
const StatementKey *game_light_keys(unsigned int *count);
const StatementKey *game_tilemap_keys(unsigned int *count);
// the keys of the look of the dialogs, and their count into `count` (game_words.c)
const StatementKey *game_dialog_look_keys(unsigned int *count);
// the look of the dialogs of a game with no line for it (game_dialog_look.c)
void game_dialog_look_begun(Reddo2dGame *game);
// The look of the dialogs from the words of its line. The answer is REDDO2D_READ, or a refusal (game_dialog_look.c)
unsigned int game_dialog_look_read(GameRead *read, const StatementWord *words, unsigned int count);

// The statement of the words of one line of the first walk, which begins at `at` in the text. The answer is
// REDDO2D_READ, or a refusal of game_format.md (game_statement.c)
unsigned int game_statement_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
// A light, a point of a freeform light, or a blend style, from the words of one line of the first walk. Each keeps
// `at`, the place of its line in the text. The answer is REDDO2D_READ, or a refusal of game_format.md
// (game_light.c)
unsigned int game_light_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
unsigned int game_light_point_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
unsigned int game_style_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
// The light of each point found, then the points sorted by their light, each in the order of the file. Then the shape
// and the sprite of each light checked. The sort takes a cell from `owner`, which it gives back. The answer is
// REDDO2D_READ, or a refusal at the line in `line_out`. The text is the `length` bytes at `text` (game_light.c)
unsigned int game_lights_resolved(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                  unsigned int *line_out);
// The bits of the layers that the word names, the names apart by commas, into `layers`. The answer is REDDO2D_READ,
// REDDO2D_UNKNOWN for a word of no layer or an empty name, or REDDO2D_TWICE (game_light.c)
unsigned int game_layers_read(StatementWord word, unsigned int *layers);
// The bits of the rendering layers that the word names into `rendering`. Each is a whole number below
// REDDO2D_RENDERING_LAYERS, and a comma comes between two. The answer is REDDO2D_READ, REDDO2D_RANGE for a number past
// the layers, or REDDO2D_TWICE. A word that is no number or is empty gives its refusal (game_light.c)
unsigned int game_rendering_read(StatementWord word, unsigned int *rendering);
// An instance from the words of one line of the first walk. It keeps `at`, the place of its line in the text, and the
// place of the word of its parent. The answer is REDDO2D_READ, or a refusal of game_format.md (game_instance.c)
unsigned int game_instance_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
// The object of each instance found, then its parent among the names of the instances. The names take a cell from
// `owner`, which goes back. The answer is REDDO2D_READ, or a refusal at the line in `line_out` (game_instance.c)
unsigned int game_instances_found(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                  unsigned int *line_out);
// Each value that the line of an instance does not give, taken from its object (game_instance.c)
void game_instances_filled(Reddo2dGame *game);
// A point of a shape caster from the words of one line of the first walk. The point keeps `at`, the place of its line
// in the text. The answer is REDDO2D_READ, or a refusal of game_format.md (game_caster.c)
unsigned int game_caster_point_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
// The object of each caster point found, and the points sorted by their object, each in the order of the file. Then
// each object takes the first of its points and their count. The sort takes a cell from `owner`, which it gives back.
// The answer is REDDO2D_READ, or a refusal at the line in `line_out` (game_caster.c)
unsigned int game_caster_points_resolved(Reddo2dGame *game, const char *text, unsigned int length,
                                         const CellOwner *owner, unsigned int *line_out);
// The caster layers and the points that `object` takes from its parent `parent`, EMBED_NULL for none. An object with no
// caster layers then shadows each layer (game_caster.c)
void game_caster_parented(Reddo2dObject *object, const Reddo2dObject *parent);
// The casters of the objects checked after they take from their parents. A point of an object that is not a shape
// caster is REDDO2D_UNKNOWN at the line of the point. A shape caster of 1 or 2 points is REDDO2D_RANGE at the line of
// its object. The answer is REDDO2D_READ, or one of those refusals at the line in `line_out` (game_caster.c)
unsigned int game_casters_checked(const Reddo2dGame *game, unsigned int *line_out);
// A tilemap from the words of one line of the first walk. It keeps `at`, the place of its line in the text, and no map
// yet. The answer is REDDO2D_READ, or a refusal of game_format.md (game_tilemap.c)
unsigned int game_tilemap_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
// The map of each tilemap found among the sorted names. The answer is REDDO2D_READ, or a refusal at the line in
// `line_out`. The text is the `length` bytes at `text` (game_tilemap.c)
unsigned int game_tilemaps_resolved(Reddo2dGame *game, const char *text, unsigned int length, unsigned int *line_out);
// A global variable from the words of one line of the first walk. The answer is REDDO2D_READ, or a refusal of
// game_format.md (game_global.c)
unsigned int game_global_read(GameRead *read, const StatementWord *words, unsigned int count);
// The word of the line `line` as a number, a truth, or a text in quotes into `number`. The answer is REDDO2D_READ, or a
// refusal (game_array.c)
unsigned int game_number_read(Reddo2dGame *game, StatementWord word, unsigned int line, Reddo2dNumber *number);
// The text `word` of the line `line` kept among those of `game`, and its place into `number`. An entity goes in as its
// character. The answer is REDDO2D_READ, or REDDO2D_TABLE_FULL (game_array.c)
unsigned int game_text_kept(Reddo2dGame *game, StatementWord word, unsigned int line, Reddo2dNumber *number);
// The word into `name`, where it has no dot and no bracket. The answer is REDDO2D_READ, REDDO2D_UNKNOWN for one with
// such a byte, or REDDO2D_TEXT_LONG (game_array.c)
unsigned int game_plain_name_set(char *name, StatementWord word);
// An array from the words of one line of the first walk, and the place of the line of a struct of `count` words at
// `at`. The answer is REDDO2D_READ, or a refusal of game_format.md (game_array.c)
unsigned int game_array_read(GameRead *read, const StatementWord *words, unsigned int count);
unsigned int game_struct_kept(GameRead *read, unsigned int count, unsigned int at);
// The arrays sorted by their names, and each struct read from its line of the `length` bytes at `text`. The answer is
// REDDO2D_READ, or a refusal at `line_out` (game_array.c)
unsigned int game_arrays_resolved(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                  unsigned int *line_out);
// the place of the array of the name `word`, REDDO2D_NONE where none (game_array.c)
unsigned int game_array_found(const Reddo2dGame *game, StatementWord word);
// the place of the property `word` among those of `array`, REDDO2D_NONE where none (game_array.c)
unsigned int game_property_found(const Reddo2dGame *game, const Reddo2dArray *array, StatementWord word);
// The reference `word`, which comes after `global.`. Its code of REDDO2D_SOURCE_* goes into `source`. The place of its
// global variable or of its array goes into `place`, and an element goes into the REDDO2D_ELEMENT_DEPTH records at
// `element`. The answer is REDDO2D_READ, or a refusal (game_array.c)
unsigned int game_reference_read(const Reddo2dGame *game, StatementWord word, unsigned int *source, unsigned int *place,
                                 Reddo2dElement *element);
// The global variables sorted by their names, through a cell from `owner`. The answer is REDDO2D_READ, REDDO2D_TWICE
// at the later line of two with one name in `line_out`, or REDDO2D_NO_CELL (game_global.c)
unsigned int game_globals_sorted(Reddo2dGame *game, const CellOwner *owner, unsigned int *line_out);
// The place of the global variable of the name `name`, whose REDDO2D_CHAIN_BYTES end in 0, REDDO2D_NONE where none
// (game_global.c)
unsigned int game_global_found(const Reddo2dGame *game, const char *name);
// The source of the terminated `word` into `action`, where it is `global.<name>`. The answer is REDDO2D_NONE for
// another word, REDDO2D_READ, or REDDO2D_NAME_UNKNOWN (game_global.c)
unsigned int game_global_sourced(const Reddo2dGame *game, const char *word, Reddo2dAction *action);
// The variable and the value of an action or a condition of `global` of the rule `rule`, from the chain `chain` into
// `action`. The value is a number, a truth, or a variable as a source gives it. The answer is REDDO2D_READ, or a
// refusal (game_global.c)
unsigned int game_global_action_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                     Reddo2dAction *action);
// The head of a cutscene from the words of one line of the first walk. The lines after it are its steps. The answer is
// REDDO2D_READ, or a refusal of game_format.md (game_cutscene.c)
unsigned int game_cutscene_read(GameRead *read, const StatementWord *words, unsigned int count);
// A step of the cutscene of the walk, from the words of the line at `at`, or the `end` that closes the cutscene. The
// answer is REDDO2D_READ, or a refusal at `read->line` (game_cutscene.c)
unsigned int game_step_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at);
// The object of each cutscene found among the sorted names. The answer is REDDO2D_READ, or REDDO2D_NAME_UNKNOWN at the
// line in `line_out` (game_cutscene.c)
unsigned int game_cutscenes_resolved(Reddo2dGame *game, unsigned int *line_out);
// the place of the first step of each cutscene among the sorted rules (game_cutscene.c)
void game_cutscenes_placed(Reddo2dGame *game);
// The cutscene of a start, a call or a stop of the rule `rule`, from the chain `chain` into `action`. A call is an
// action of a cutscene alone. A cutscene with an object needs a `self` of that object. The answer is REDDO2D_READ, or a
// refusal (game_cutscene.c)
unsigned int game_cutscene_action_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                       Reddo2dAction *action);
// The words of a `text`, a `menu`, a `choice` or a `cancel` into the rule `rule`, whose flow it has. The answer is
// REDDO2D_READ, or a refusal (game_dialog.c)
unsigned int game_dialog_read(const StatementWord *words, unsigned int count, Reddo2dRule *rule);
// Whether each mark of the texts of the step `rule` reads, and whether the game has a font for them. The answer is
// REDDO2D_READ, or a refusal (game_dialog.c)
unsigned int game_dialog_checked(const Reddo2dGame *game, const Reddo2dRule *rule);
// The global variable and the digits of an `input_number` of the rule `rule`, from the chain `chain` into `action`. The
// answer is REDDO2D_READ, or a refusal (game_dialog.c)
unsigned int game_input_number_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                    Reddo2dAction *action);
// The words of a `move`, a `turn` or a `jump` of the rule `rule`, from the chain `chain` into `action`. The answer is
// REDDO2D_READ, or a refusal (game_walk.c)
unsigned int game_walk_read(const Reddo2dGame *game, const Reddo2dChain *chain, Reddo2dAction *action);
// The code of the side that the word names into `number`. The answer is REDDO2D_READ, or REDDO2D_UNKNOWN
// (game_walk.c)
unsigned int game_facing_read(StatementWord word, double *number);
// The two whole numbers of a `random` into the box of `action`, each from -`most` to `most`. A `floor` has no number.
// The answer is REDDO2D_READ, or a refusal (game_rule.c)
unsigned int game_chance_read(const Reddo2dChain *chain, double most, Reddo2dAction *action);
// Whether the name of a sprite begins with the name of an atlas: REDDO2D_READ, or REDDO2D_NAME_UNKNOWN. An empty name
// names no sprite, and the answer is REDDO2D_READ (game_statement.c)
unsigned int game_sprite_found(const Reddo2dGame *game, const char *sprite);
// The record of the kind `kind` that the second word of the line at `at` names, into `index`. The answer is
// REDDO2D_READ, or a refusal (game_statement.c)
unsigned int game_line_named(const Reddo2dGame *game, const char *text, unsigned int length, unsigned int at,
                             unsigned int kind, unsigned int *index);
// The word read as a whole number from `low` to `high` into `value`. The answer is REDDO2D_READ, REDDO2D_NUMBER, or
// REDDO2D_RANGE (game_statement.c)
unsigned int game_whole(StatementWord word, double low, double high, unsigned int *value);
// the same for the word by place `place` of the statement `statement`, whose limits the ruleset has (game_statement.c)
unsigned int game_placed_whole(unsigned int statement, unsigned int place, StatementWord word, unsigned int *value);
// The object of each variable, each instance and each caster point found, and the map of each tilemap. Then come the
// parent of each object, and the values, the caster layers and the points that each object takes from its parent. Then
// come the variables of each object, those of its parents first. Last comes the check of the casters. The answer is
// REDDO2D_READ, or a refusal at the line in `line_out`. The text is the `length` bytes at `text` (game_statement.c)
unsigned int game_objects_resolved(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                   unsigned int *line_out);
// The rule of the line at the place `at` of the `length` bytes at `text`, read into `rule`. A step of a cutscene has
// its event, its cutscene and its flow already. The answer is
// REDDO2D_READ, or a refusal of game_format.md (game_rule.c)
unsigned int game_rule_read(const Reddo2dGame *game, const char *text, unsigned int length, unsigned int at,
                            Reddo2dRule *rule);
// The code of the variable that the world keeps and whose name is the word, REDDO2D_NONE where none (game_rule.c)
unsigned int game_variable_kept(StatementWord word);
// the code of the verb at `at` of the words of the verbs (game_rule.c)
unsigned int game_verb_code(unsigned int at);
// the terminated text as a word (game_rule.c)
StatementWord game_word(const char *text);
// the place of the thing of the kind `kind` that the terminated `name` names, REDDO2D_NONE where none (game_rule.c)
unsigned int game_named(const Reddo2dGame *game, const char *name, unsigned int kind);
// The values of an action of a sound from `chain` into `action`, whose kind and whose deck the read of the verb set.
// The answer is REDDO2D_READ, or a refusal (game_sound.c)
unsigned int game_sound_read(const Reddo2dGame *game, const Reddo2dChain *chain, Reddo2dAction *action);
// The values of an action of a picture of the rule `rule` from `chain` into `action`, whose kind is its place. The
// answer is REDDO2D_READ, or a refusal (game_picture.c)
unsigned int game_picture_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                               Reddo2dAction *action);
// The values of an action of the whole screen from `chain` into `action`, whose kind is its place. The answer is
// REDDO2D_READ, or a refusal (game_screen.c)
unsigned int game_screen_read(const Reddo2dGame *game, const Reddo2dChain *chain, Reddo2dAction *action);
// The values of the action of the game of the chain `chain` of the rule `rule` into `action`, whose verb the read
// found. The answer is REDDO2D_READ, or a refusal (game_world.c)
unsigned int game_world_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                             Reddo2dAction *action);
// The source of the terminated `word` of the rule `rule` into `action`: `self.<variable>`, `other.<variable>` in a
// collision, or `<object>.<variable>`. The answer is REDDO2D_NONE for a word that names no source, and the source is
// then a number. Else it is REDDO2D_READ, or a refusal for a variable that is not there or is a count or a sprite
// (game_rule.c)
unsigned int game_source_read(const Reddo2dGame *game, const Reddo2dRule *rule, const char *word,
                              Reddo2dAction *action);
// The amount and the corners of a `draw_healthbar` of the rule `rule`, from the chain `chain` into `action`. The answer
// is REDDO2D_READ, or a refusal (game_world.c)
unsigned int game_healthbar_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                 Reddo2dAction *action);
// The parent of a `parent.set` of the rule `rule`, from the chain `chain` into `action`. It is `none`, `self`, `other`
// in a collision, or an object, whose first instance is the parent. The answer is REDDO2D_READ, or a refusal
// (game_world.c)
unsigned int game_parent_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                              Reddo2dAction *action);
// The variable of the star `star` of an instance of the object `object` into `variable`. The answer is REDDO2D_READ,
// or REDDO2D_NAME_UNKNOWN (game_rule.c)
unsigned int game_variable_found(const Reddo2dGame *game, unsigned int object, const char *star,
                                 unsigned int *variable);
// The text and the place of a `draw_text` of the rule `rule`, from the chain `chain` into `action`. The answer is
// REDDO2D_READ, or a refusal (game_world.c)
unsigned int game_text_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                            Reddo2dAction *action);

#endif

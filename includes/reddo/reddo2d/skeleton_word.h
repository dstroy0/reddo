// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_word.h: the words of a skeleton from its ruleset (rulesets/skeleton.rrs). The code has the number of each
// record, key, list, timeline and table of words, and the ruleset has the word of each number. The read and each
// source that writes a statement take their words here (skeleton_rules.c, skeleton_timelines.c, skeleton_word.c)
#ifndef REDDO2D_SKELETON_WORD_H
#define REDDO2D_SKELETON_WORD_H
#include "skeleton.h"
#include "statement.h"

// The tables of words of STATEMENT_WORD, by their place in skeleton_words()
#define SKELETON_WORDS_INHERIT 0u
#define SKELETON_WORDS_BLEND 1u
#define SKELETON_WORDS_POSITION 2u
#define SKELETON_WORDS_SPACING 3u
#define SKELETON_WORDS_ROTATE 4u
#define SKELETON_WORDS_TYPE 5u
#define SKELETON_WORDS_SHAPE 6u
#define SKELETON_WORDS_DIRECTION 7u
#define SKELETON_WORDS_CURVE 8u
#define SKELETON_WORDS_SEQUENCE 9u
#define SKELETON_WORDS_PROPERTY 10u
#define SKELETON_WORDS_SCALE 11u
#define SKELETON_WORDS_UNIT 12u
#define SKELETON_WORDS_TIMELINE 13u
#define SKELETON_WORDS_RECORD 14u
#define SKELETON_WORDS_LIST 15u
#define SKELETON_WORDS_ORDER 16u
#define SKELETON_WORDS_WORD 17u
#define SKELETON_WORDS_TABLES 18u

// the words of SKELETON_WORDS_RECORD after the one of SKELETON_RULES_ATTACHMENT
#define SKELETON_RECORD_PSD 13u
#define SKELETON_RECORD_TIMELINES 24u
#define SKELETON_RECORD_UNITS 25u

// the keys of SKELETON_WORDS_LIST
#define SKELETON_LIST_UVS 0u
#define SKELETON_LIST_TRIANGLES 1u
#define SKELETON_LIST_EDGES 2u
#define SKELETON_LIST_LENGTHS 3u
#define SKELETON_LIST_BIND 4u
#define SKELETON_LIST_VERTICES 5u
#define SKELETON_LISTS 6u

// the places of the numbers of the head, of its truths after them, and of its texts
#define SKELETON_HEAD_X 0u
#define SKELETON_HEAD_Y 1u
#define SKELETON_HEAD_FPS 2u
#define SKELETON_HEAD_REFERENCE_SCALE 3u
#define SKELETON_HEAD_IMAGES_ENABLED 4u
#define SKELETON_HEAD_AUDIO_ENABLED 5u
#define SKELETON_HEAD_BLEND_AMOUNTS 6u
#define SKELETON_HEAD_VALUES 7u
#define SKELETON_HEAD_IMAGES 0u
#define SKELETON_HEAD_AUDIO 1u
#define SKELETON_HEAD_HASH 2u
#define SKELETON_HEAD_SPINE 3u
#define SKELETON_HEAD_TEXTS 4u

// the places of the two counts of a layout, and of the values of an animation
#define SKELETON_LAYOUT_COLUMNS 0u
#define SKELETON_LAYOUTS 2u
#define SKELETON_SEQUENCE_START 0u
#define SKELETON_SEQUENCE_LAYERED 1u
#define SKELETON_SEQUENCE_EXPORT 2u
#define SKELETON_SEQUENCE_ADDITIVE 3u
#define SKELETON_SEQUENCE_YAW 4u
#define SKELETON_SEQUENCE_VALUES 5u

// the numbers of a map of a transform constraint
#define SKELETON_MAP_NUMBERS 4u

// The records of the ruleset of a skeleton (rulesets/skeleton.rrs). The constraints stand in the order of their kinds,
// and the types of an attachment from SKELETON_RULES_REGION in the order of their codes. SKELETON_RULES_KEYED is the
// key of an event in an animation, and SKELETON_RULES_ATTACHMENT has the values that each type of attachment shares
#define SKELETON_RULES_BONE 0u
#define SKELETON_RULES_SLOT 1u
#define SKELETON_RULES_IK 2u
#define SKELETON_RULES_EVENT (SKELETON_RULES_IK + REDDO2D_CONSTRAINT_KINDS)
#define SKELETON_RULES_KEYED 8u
#define SKELETON_RULES_SKIN 9u
#define SKELETON_RULES_TAG 10u
#define SKELETON_RULES_PAINT 11u
#define SKELETON_RULES_ATTACHMENT 12u
#define SKELETON_RULES_REGION 13u
#define SKELETON_RULES_PSD 20u
#define SKELETON_RULES_HEAD 21u
#define SKELETON_RULES_SIZE 22u
#define SKELETON_RULES_LAYOUT 23u
#define SKELETON_RULES_ANIMATION 24u
#define SKELETON_RULES_PLACEHOLDER 25u
#define SKELETON_RULES_STRINGS 26u
#define SKELETON_RULES_END 27u
#define SKELETON_RULES_TIME 28u
#define SKELETON_RULES_ORDER 29u
#define SKELETON_RULES_COLOR 30u
#define SKELETON_RULES 31u

// the record of a linked mesh
#define SKELETON_RULES_LINKED (SKELETON_RULES_REGION + REDDO2D_ATTACHMENT_LINKEDMESH)

// The rules of a record, in the tables of the ruleset (rules.h). First are its keys with their count, and then the
// default of each of its values. Then comes the place of the value that each one takes where the text leaves it out.
//
// `word` is the first word of the line of the record. `list` has the first word of each of its lists, in the order of
// the SKELETON_LIST_*, EMBED_NULL for one that it does not have
typedef struct
{
    const StatementKey *keys;
    unsigned int count;
    const double *defaults;
    const unsigned char *taken;
    const char *word;
    const char *list[SKELETON_LISTS];
} SkeletonRules;

// whether the program has the ruleset of a skeleton: 1, or 0 (skeleton_rules.c)
int skeleton_rules_ready(void);
// the rules of the record `record`, a SKELETON_RULES_* (skeleton_rules.c)
const SkeletonRules *skeleton_rules(unsigned int record);
// the keys of the record `record_` and their count, as two arguments
#define SKELETON_RULED(record_) skeleton_rules(record_)->keys, skeleton_rules(record_)->count
// the tables of words of the skeleton (skeleton_rules.c)
const StatementWords *skeleton_words(void);
// The first record whose line begins with the word `word`, a SKELETON_RULES_*, REDDO2D_NONE for none (skeleton_rules.c)
unsigned int skeleton_statement(StatementWord word);
// The list that a line with the first word `word` has in an attachment of the type `type`, a SKELETON_LIST_*. A type of
// REDDO2D_NONE is each type. The answer is REDDO2D_NONE for no list (skeleton_rules.c)
unsigned int skeleton_list(unsigned int type, StatementWord word);

// A timeline of the ruleset: its word in a file and its key in the program. Then the kind of the record that owns it,
// and the kinds of a constraint as bits. Then its unit, a REDDO2D_UNIT_*, the count of its curves and the count of its
// values. Each value has its name, its type, a STATEMENT_*, the table of its words, and its place among the values of
// its constraint
typedef struct
{
    const char *word;
    const char *key;
    unsigned int kind;
    unsigned int constraints;
    unsigned int unit;
    unsigned int curves;
    unsigned int values;
    const char *name[REDDO2D_KEY_VALUES];
    unsigned char type[REDDO2D_KEY_VALUES];
    unsigned char table[REDDO2D_KEY_VALUES];
    unsigned char place[REDDO2D_KEY_VALUES];
} SkeletonTimelineRule;
// The timeline `timeline`. Then the same timeline of the constraints of the kind `kind`, which have mixes of their own
// (skeleton_timelines.c)
const SkeletonTimelineRule *skeleton_timeline_ruled(unsigned int timeline);
const SkeletonTimelineRule *skeleton_constraint_timeline(unsigned int kind, unsigned int timeline);
// the verbs of the timelines for the read of a chain, in their order, with their count (skeleton_timelines.c)
const Reddo2dVerbRow *skeleton_verbs(unsigned int *count);
// the values of a timeline of an attachment that have a word before them (rulesets/skeleton.rrs)
#define SKELETON_ATTACHED_SKIN 1u
#define SKELETON_ATTACHED_OFFSET 2u
// the word of the timeline `timeline` onto `out`, with its bracket and its unit after it (skeleton_timelines.c)
void skeleton_timeline_put(VerbaLinea *out, unsigned int timeline);

// The word `word` of SKELETON_WORDS_WORD, which are the words of a statement that are no key and no value of a table
// (skeleton_rules.c)
#define SKELETON_WORD_CURVE 0u
#define SKELETON_WORD_DEFAULT 1u
#define SKELETON_WORD_SHARE 2u
#define SKELETON_WORD_AUTOMATIC 3u
#define SKELETON_WORD_SEPARATE 4u
#define SKELETON_WORD_ROOT 5u
const char *skeleton_word(unsigned int word);

// The keys of the record of the kind `kind`, REDDO2D_SKELETON_BONE, _SLOT, _EVENT or _CONSTRAINT, with their count into
// `count`. A constraint is of the kind `constraint`. The export to another program finds the value of a key by them
// (skeleton_rules.c)
const StatementKey *skeleton_record_keys(unsigned int kind, unsigned int constraint, unsigned int *count);
// the keys of an attachment of the type `type`, with their count into `count` (skeleton_rules.c)
const StatementKey *skeleton_attachment_keys(unsigned int type, unsigned int *count);

// The first word of the line of the record `record`, a SKELETON_RULES_*. Then that word with a blank after it onto
// `out`, and whether the line `line` begins with it. Last is the line that ends a block onto `out` (skeleton_word.c)
const char *skeleton_statement_word(unsigned int record);
void skeleton_statement_put(VerbaLinea *out, unsigned int record);
int skeleton_begins(StatementLine line, unsigned int record);
void skeleton_end_put(VerbaLinea *out);
// The key of the record `record` with the value at the place `place`, EMBED_NULL for none. `type` is STATEMENT_NUMBER
// for each kind of value. It is STATEMENT_NAME, STATEMENT_LIST or STATEMENT_TEXT for those, whose places count on their
// own. Then the word of that key, and whether the word `word` is one of its words. Last is its word onto `out` between
// two blanks (skeleton_word.c)
const StatementKey *skeleton_key(unsigned int record, unsigned int type, unsigned int place);
const char *skeleton_key_word(unsigned int record, unsigned int type, unsigned int place);
int skeleton_key_is(StatementWord word, unsigned int record, unsigned int type, unsigned int place);
void skeleton_key_word_put(VerbaLinea *out, unsigned int record, unsigned int type, unsigned int place);
// The place of the value whose key in the record `record` is the word `word`, REDDO2D_NONE for no such key. Then the
// list of the row `row` of a skin: SKELETON_SKIN_BONES, the kind of a constraint plus 1, or SKELETON_SKIN_VALUE for a
// key that is no list. Last is the same for the key `word`, REDDO2D_NONE for no key (skeleton_word.c)
#define SKELETON_SKIN_BONES 0u
#define SKELETON_SKIN_VALUE (REDDO2D_CONSTRAINT_KINDS + 1u)
unsigned int skeleton_value_place(StatementWord word, unsigned int record);
unsigned int skeleton_skin_list(unsigned int row);
unsigned int skeleton_skin_key(StatementWord word);
// the word of the list `list` of a skin, SKELETON_SKIN_BONES or the kind of a constraint plus 1 (skeleton_word.c)
const char *skeleton_skin_word(unsigned int list);
// the color 0xaarrggbb of the name `word` into `color`: 1, or 0 for a name of no color (skeleton_word.c)
int skeleton_color_named(StatementWord word, unsigned int *color);
// The first word of the list `list`, a SKELETON_LIST_*, in an attachment of the type `type`. Then the list that the
// line `line` has, REDDO2D_NONE for no list (skeleton_word.c)
const char *skeleton_list_word(unsigned int type, unsigned int list);
unsigned int skeleton_line_list(StatementLine line);
// Whether a key with no word for its skin names the skin `name`. Then the skin `skin` of a key onto `out`, which
// that skin leaves out, and the same for each skin. Last is the place `offset` of the first vertex of a key
// (skeleton_word.c)
int skeleton_default_skin(const char *name);
void skeleton_attached_skin_put(VerbaLinea *out, const char *skin);
void skeleton_attached_skin_named(VerbaLinea *out, const char *skin);
void skeleton_attached_offset_put(VerbaLinea *out, unsigned int offset);
// The word of the code `code` in the table `table`, a SKELETON_WORDS_*. Then the line that opens the skin of a key that
// names none, onto `out` (skeleton_word.c)
const char *skeleton_code_word(unsigned int table, unsigned int code);
void skeleton_default_skin_put(VerbaLinea *out);
// the word of the curve `curve`, a REDDO2D_CURVE_*, and that word onto `out` after the word of a curve
// (skeleton_word.c)
const char *skeleton_curve_word(unsigned int curve);
void skeleton_curve_put(VerbaLinea *out, unsigned int curve);

#endif

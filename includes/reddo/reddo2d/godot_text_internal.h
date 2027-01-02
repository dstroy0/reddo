// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// godot_text_internal.h: what the import and the export of a text of Godot share (godot_text.h)
#ifndef REDDO2D_GODOT_TEXT_INTERNAL_H
#define REDDO2D_GODOT_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text.h"
#include "json_text_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "rules.h"
#include "statement.h"

// the values inside each other at most
#define GODOT_DEPTH 48u
// the marks of a file, each a word of its own. The last one begins a comment
#define GODOT_MARKS "{}[](),:=;"

// the first section of a scene and that of a resource
#define GODOT_SCENE "gd_scene"
#define GODOT_RESOURCE "gd_resource"

// The words of the text. A section and a value with a body end in JSON_BODY, and JSON_END ends that body. GODOT_HEAD is
// a key of the head of a section whose value has a body. JSON_SET is before a property with the name of such a word
#define GODOT_HEAD "head"
#define GODOT_DICTIONARY "dictionary"
#define GODOT_STRING "string"
// The statements in the body of a list, a call and a dictionary. JSON_ITEM is an item. The others are a word with no
// quotes, a row of numbers, and the type of a typed list. A pair is an entry of a dictionary whose key is no string and
// no number
#define GODOT_WORD "word"
#define GODOT_ROW "row"
#define GODOT_OF "of"
#define GODOT_PAIR "pair"
// the comma after the last item of a list
#define GODOT_COMMA ","
// the statements in the body of a string: a line with its line end, and a part with none
#define GODOT_LINE "line"
#define GODOT_PART "part"

// The records of a ruleset, and the codes of the first one in their order (godot3.rrs)
#define GODOT_LAYOUT "layout"
#define GODOT_JOINED "joined"
#define GODOT_SPACED "spaced"
#define GODOT_TIGHT "tight"
#define GODOT_PAD 0u
#define GODOT_SPREAD 1u
#define GODOT_COLON 2u
#define GODOT_EMPTY 3u
#define GODOT_GROUPS 4u
#define GODOT_BODY 5u
#define GODOT_BARE 6u
#define GODOT_NEXT 7u
#define GODOT_LAST 8u
#define GODOT_FIRST 9u
#define GODOT_RESOURCE_LAST 10u
#define GODOT_CODES 11u

// whether `word` is a number, a color, `true`, `false`, `null`, `nan` or an infinity, which have no quotes and no
// brackets
int godot_scalar_is(StatementWord word);
// whether `word` is one of the statements in a body
int godot_statement_is(StatementWord word);
// The inside `text` of a string onto `out` with an entity for each escaped quote, `&`, line end and return
void godot_entities_put(VerbaLinea *out, StatementWord text);
// the word `word` of a statement onto `out` as the inside of a string, with the bytes of those entities
void godot_plain_put(VerbaLinea *out, StatementWord word);
// The statements `text`, a text with no `format` and no `blank`, as the file of the ruleset `rules` onto `out`. What
// the file is goes into `root`, and the line of a refusal into `line`. `end` is the line end of the file. The answer is
// that of the export
unsigned int godot_file_put(StatementWord text, const Reddo2dRules *rules, const char *end, Reddo2dShadow *out,
                            unsigned int *root, unsigned int *line);

#endif

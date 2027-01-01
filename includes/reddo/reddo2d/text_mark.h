// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// text_mark.h: the marks in a text that a cutscene shows, read one after another. The words are those of the texts of
// Ren'Py. A mark is one character, the end of a line, the value of a variable in brackets, or a tag in braces.
//
// `[[` is a bracket and `{{` is a brace. `&quot;` is a quote, as a text stands in quotes, and `&amp;` is the character
// `&`. The world, the bake of the glyphs and the draw read a text through this one reader, and they count the same
#ifndef REDDO2D_TEXT_MARK_H
#define REDDO2D_TEXT_MARK_H
#include "game.h"
#include "statement.h"

// The kinds of a mark. They are the end of the text, a character, the end of a line, and the value of a variable. Then
// come a color and the end of it, a wait, a speed of the characters, and the end with no wait for the player
#define REDDO2D_MARK_END 0u
#define REDDO2D_MARK_CHARACTER 1u
#define REDDO2D_MARK_LINE 2u
#define REDDO2D_MARK_VALUE 3u
#define REDDO2D_MARK_COLOR 4u
#define REDDO2D_MARK_COLOR_END 5u
#define REDDO2D_MARK_WAIT 6u
#define REDDO2D_MARK_SPEED 7u
#define REDDO2D_MARK_NO_WAIT 8u

// the speed of the characters of a text in a second, where no tag gives another one
#define REDDO2D_MARK_SPEED_DEFAULT 60

// A mark: its kind and its bytes in the text. `value` is the character, the place of the global variable, or the color
// with its alpha whole. `number` is in 16.16. For a wait it has the seconds, and 0 waits for the player. For a speed it
// has the characters of one second, and 0 shows all of them at once. A variable is a reference of the source `source`
// at the place `value`, and an element has its records in `element`
typedef struct
{
    unsigned int kind;
    unsigned int bytes;
    unsigned int value;
    embed_i32 number;
    unsigned int source;
    Reddo2dElement element[REDDO2D_ELEMENT_DEPTH];
} Reddo2dTextMark;

// The mark at `at` of the terminated `text` of `game`, whose bound is REDDO2D_CHAIN_BYTES, into `mark`. The answer is
// REDDO2D_READ, or one of these refusals:
// - REDDO2D_UNKNOWN for a tag that is none of these, and for a bracket or a brace that does not close
// - REDDO2D_NAME_UNKNOWN for a variable that the game does not have
// - REDDO2D_NUMBER or REDDO2D_RANGE for the number or the color of a tag
unsigned int reddo2d_text_mark_read(const Reddo2dGame *game, const char *text, unsigned int at, Reddo2dTextMark *mark);

// The text `word` with each entity as its character onto `plain`, and a 0 after it. `plain` has room for the bytes of
// the word and one more. The answer is its bytes
unsigned int reddo2d_text_plain(StatementWord word, char *plain);

// whether each mark of `text` reads: REDDO2D_READ, or the first refusal
unsigned int reddo2d_text_marks_checked(const Reddo2dGame *game, const char *text);

#endif

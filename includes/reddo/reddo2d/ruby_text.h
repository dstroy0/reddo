// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ruby_text.h: a file of the Marshal format of Ruby as a text of reddo, and back (rpgmaker_ruby.md). RPG Maker XP, VX
// and VX Ace keep their maps, their database and their scripts in such files.
//
// Each value of the file is a statement or the words of one. The text names what the file gives by a number: a name of
// a member, and an object that comes a second time. Thus an edit can add an object, and the export works out the
// numbers again. The file packs each script, and the text has its lines. The ruleset `ruby` gives the classes whose
// bytes are a table or numbers (rules.h).
//
// The export of a text that no edit changed gives each byte of the file again
#ifndef REDDO2D_RUBY_TEXT_H
#define REDDO2D_RUBY_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dRubyTextCfg Reddo2dRubyTextCfg;

// The `length` bytes at `text`, a file of the Marshal format 4.8, as a text of reddo onto `text_out`. A note goes onto
// `notes_out` with the line 0 where an export of the text would not give each byte of the file. The answer is
// REDDO2D_READ, or one of these refusals, with the place of the byte in `line_out`:
// - REDDO2D_NO_HEAD for a file that does not begin with the version 4.8
// - REDDO2D_UNREAD for a value that the format does not have, or that passes the end of the file
// - REDDO2D_BLOCK for more than RUBY_DEPTH values inside each other
// - REDDO2D_TABLE_FULL for more than RUBY_SYMBOLS names
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_ruby_text_imported(const Reddo2dRubyTextCfg *args);
// The `length` bytes at `text`, such a text, as a file of the Marshal format onto `text_out`. The answer is
// REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `format ruby`
// - REDDO2D_WORD_COUNT for a statement with too few or too many words
// - REDDO2D_BLOCK for a body with no `end`, or for more than RUBY_DEPTH of them inside each other
// - REDDO2D_UNKNOWN for a statement that a body does not have, and for a value of no kind
// - REDDO2D_NUMBER or REDDO2D_RANGE for a number that does not read or that its place does not hold
// - REDDO2D_NAME_UNKNOWN for a `link` with no `label` before it
// - REDDO2D_TABLE_FULL, REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_ruby_text_exported(const Reddo2dRubyTextCfg *args);

struct Reddo2dRubyTextCfg
{
    const char *text;
    unsigned int length;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*imported)(const Reddo2dRubyTextCfg *args);
    unsigned int (*exported)(const Reddo2dRubyTextCfg *args);
} Reddo2dRubyTextNs;
EMBED_TABLE_LAYOUT(Reddo2dRubyTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dRubyTextNs reddo2d_ruby_text EMBED_UNUSED = {
    .imported = reddo2d_ruby_text_imported,
    .exported = reddo2d_ruby_text_exported,
};

#endif

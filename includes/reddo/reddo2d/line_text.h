// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// line_text.h: a file with a record on each line as a text of reddo, and back. The compact atlas of Phaser 4 is such a
// file, a `.pct`, and its text is an atlas text (atlas_format.md).
//
// The ruleset `pct` gives the mark of each record and its fields, with the byte before each one (rules.h). A line
// becomes a statement of its record. A line that no record fits is a statement `line` with its bytes. Thus the export
// of a text that no edit changed gives each byte of the file again
#ifndef REDDO2D_LINE_TEXT_H
#define REDDO2D_LINE_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dLineTextCfg Reddo2dLineTextCfg;

// The `length` bytes at `text`, a `.pct` file, as an atlas text onto `text_out`. A note goes onto `notes_out` as
// `<line>: <text>` for each line that no record fits. One more goes there with the line 0 where an export of the text
// would not give each byte of the file. The answer is REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a file whose first line has no `PCT:`
// - REDDO2D_RANGE for a version past 1, which the reader of Phaser does not take
// - REDDO2D_TEXT_LONG for a line past REDDO2D_STATEMENT, REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_line_text_imported(const Reddo2dLineTextCfg *args);
// The `length` bytes at `text`, such a text, as a `.pct` file onto `text_out`. The answer is REDDO2D_READ, or one of
// these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `format pct`
// - REDDO2D_UNKNOWN for a statement or a key that the format does not have
// - REDDO2D_WORD_COUNT for a key with no value, and for a statement with no value for a field that a line must have
// - REDDO2D_NUMBER for a number that is not whole or is below 0
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_line_text_exported(const Reddo2dLineTextCfg *args);

struct Reddo2dLineTextCfg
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
    unsigned int (*imported)(const Reddo2dLineTextCfg *args);
    unsigned int (*exported)(const Reddo2dLineTextCfg *args);
} Reddo2dLineTextNs;
EMBED_TABLE_LAYOUT(Reddo2dLineTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dLineTextNs reddo2d_line_text EMBED_UNUSED = {
    .imported = reddo2d_line_text_imported,
    .exported = reddo2d_line_text_exported,
};

#endif

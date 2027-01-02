// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// renpy_text.h: a script of Ren'Py, a `.rpy` or a `.rpym` file, as a text of reddo, and back (renpy_format.md).
//
// A line of the script is a statement with the same words. A line with a block has a body, which ends with `end`. The
// lines of Python in the script stay as they are, each one a word in quotes. The comments and the empty lines stay at
// their places. The ruleset `renpy` gives the blanks before a line, and the words of a line with a block of Python
// (rules.h).
//
// A line with other blanks than those of the ruleset stays as its bytes. Thus the export of a text that no edit changed
// gives each byte of the file again
#ifndef REDDO2D_RENPY_TEXT_H
#define REDDO2D_RENPY_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dRenpyTextCfg Reddo2dRenpyTextCfg;

// The `length` bytes at `text`, a script of Ren'Py, as a text of reddo onto `text_out`. A note goes onto `notes_out`
// with the line 0 where an export of the text would not give each byte of the file. The answer is REDDO2D_READ, or one
// of these refusals at the line in `line_out`:
// - REDDO2D_UNREAD for a string or a bracket that does not close
// - REDDO2D_NOT_TEXT for a script with a byte of 0
// - REDDO2D_BLOCK for more than RENPY_DEPTH blocks inside each other
// - REDDO2D_TEXT_LONG for a line that a statement cannot hold
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_renpy_text_imported(const Reddo2dRenpyTextCfg *args);
// The `length` bytes at `text`, such a text, as a script of Ren'Py onto `text_out`. The answer is REDDO2D_READ, or one
// of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `format renpy`
// - REDDO2D_WORD_COUNT for a statement with too few or too many words
// - REDDO2D_BLOCK for a body with no `end`, for an `end` with no body, or for more than RENPY_DEPTH bodies
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_renpy_text_exported(const Reddo2dRenpyTextCfg *args);

struct Reddo2dRenpyTextCfg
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
    unsigned int (*imported)(const Reddo2dRenpyTextCfg *args);
    unsigned int (*exported)(const Reddo2dRenpyTextCfg *args);
} Reddo2dRenpyTextNs;
EMBED_TABLE_LAYOUT(Reddo2dRenpyTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dRenpyTextNs reddo2d_renpy_text EMBED_UNUSED = {
    .imported = reddo2d_renpy_text_imported,
    .exported = reddo2d_renpy_text_exported,
};

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// defold_text.h: a file of Defold as a text of reddo, and back (defold_format.md). The files of its
// editor are texts of one form, an atlas and a collection among them. That form is the text format of protocol buffers.
//
// A field of the file is a statement. A field with a message in it has a body. A string that holds such a text
// again has one too, as the `data` of an embedded component does. The ruleset `defold` gives the blanks of the file and
// the fields with such a string (rules.h). A statement `blank` has each difference. Thus the export of a text that no
// edit changed gives each byte of the file again
#ifndef REDDO2D_DEFOLD_TEXT_H
#define REDDO2D_DEFOLD_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dDefoldTextCfg Reddo2dDefoldTextCfg;

// The `length` bytes at `text`, a file of Defold, as a text of reddo onto `text_out`. A note goes onto `notes_out` with
// the line 0 where an export of the text would not give each byte of the file. The answer is REDDO2D_READ, or one of
// these refusals at the line in `line_out`:
// - REDDO2D_UNREAD for a file that is not in the text format, as where a bracket or a quote does not close
// - REDDO2D_BLOCK for more than DEFOLD_DEPTH messages inside each other
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_defold_text_imported(const Reddo2dDefoldTextCfg *args);
// The `length` bytes at `text`, such a text, as a file of Defold onto `text_out`. The answer is REDDO2D_READ, or one of
// these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `format defold`
// - REDDO2D_WORD_COUNT for a field with no value, or for words after a value
// - REDDO2D_BLOCK for a body with no `end`, or for more than DEFOLD_DEPTH of them inside each other
// - REDDO2D_UNKNOWN for a statement that a body does not have
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_defold_text_exported(const Reddo2dDefoldTextCfg *args);

struct Reddo2dDefoldTextCfg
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
    unsigned int (*imported)(const Reddo2dDefoldTextCfg *args);
    unsigned int (*exported)(const Reddo2dDefoldTextCfg *args);
} Reddo2dDefoldTextNs;
EMBED_TABLE_LAYOUT(Reddo2dDefoldTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dDefoldTextNs reddo2d_defold_text EMBED_UNUSED = {
    .imported = reddo2d_defold_text_imported,
    .exported = reddo2d_defold_text_exported,
};

#endif

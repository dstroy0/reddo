// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// lcf_text.h: a file of RPG Maker 2000 or 2003 as a text of reddo, and back (rpgmaker_lcf.md). A map is a `.lmu` file,
// the database is a `.ldb` file, and the tree of the maps is a `.lmt` file.
//
// A file is parts inside parts, each with its number and its count of bytes. The ruleset `lcf` gives the name and the
// form of each number (rules.h). The text has the names and the values, and the export works out each count again. A
// part that the ruleset does not have stays as its bytes.
//
// The export of a text that no edit changed gives each byte of the file again
#ifndef REDDO2D_LCF_TEXT_H
#define REDDO2D_LCF_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dLcfTextCfg Reddo2dLcfTextCfg;

// The `length` bytes at `text`, such a file, as a text of reddo onto `text_out`. A note goes onto `notes_out` with the
// line 0 for each part that stays as its bytes. The answer is REDDO2D_READ, or one of these refusals, with the place of
// the byte in `line_out`:
// - REDDO2D_NO_HEAD for a file whose first word the ruleset does not have
// - REDDO2D_UNREAD for a file whose parts do not end where it ends
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_lcf_text_imported(const Reddo2dLcfTextCfg *args);
// The `length` bytes at `text`, such a text, as a file onto `text_out`. The answer is REDDO2D_READ, or one of these
// refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `format lcf`
// - REDDO2D_WORD_COUNT for a member with too few or too many words
// - REDDO2D_BLOCK for a body with no `end`, or for more than LCF_DEPTH of them inside each other
// - REDDO2D_UNKNOWN for a statement or a member that a body does not have
// - REDDO2D_NUMBER or REDDO2D_RANGE for a number that does not read or that its place does not hold
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_lcf_text_exported(const Reddo2dLcfTextCfg *args);

struct Reddo2dLcfTextCfg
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
    unsigned int (*imported)(const Reddo2dLcfTextCfg *args);
    unsigned int (*exported)(const Reddo2dLcfTextCfg *args);
} Reddo2dLcfTextNs;
EMBED_TABLE_LAYOUT(Reddo2dLcfTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dLcfTextNs reddo2d_lcf_text EMBED_UNUSED = {
    .imported = reddo2d_lcf_text_imported,
    .exported = reddo2d_lcf_text_exported,
};

#endif

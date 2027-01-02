// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_text.h: the font text of reddo, a `.font` file (font_format.md), from and to a bitmap font of BMFont. That is a
// `.fnt` file, whose form is a text, an XML file or a binary. The ruleset `bmfont` is for all three (rules.h).
//
// The first statement tells the form: `font text`, `font binary`, or `font :` for an XML file. The statements after it
// have the same words in each form. The export of a text that no edit changed gives each byte of the file again:
// - A line of a text file is a statement with the blanks of the line (font_text.c).
// - An XML file goes the way of a map text (map_text.h).
// - A binary is its blocks, a statement for each record (font_binary.c)
#ifndef REDDO2D_FONT_TEXT_H
#define REDDO2D_FONT_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dFontTextCfg Reddo2dFontTextCfg;

// The `length` bytes at `text`, a bitmap font, as a font text onto `text_out`. A note goes onto `notes_out` as
// `<line>: <text>`, one for each line, tag and attribute that the ruleset does not have. The text keeps them. One more
// goes there with the line 0 where an export of the text would not give each byte of the file.
//
// The answer is REDDO2D_READ, or one of these refusals. The line of it goes into `line_out`, and for a binary the place
// of the byte:
// - REDDO2D_UNKNOWN for a file with no line of the tag `info`, `common` or `char`
// - REDDO2D_RANGE for a binary of another version than 3, or for a block of a type that the version does not have
// - REDDO2D_UNREAD for a block that passes the end of the file, or whose records do not fill it
// - a refusal of an XML file (map_text.h)
// - REDDO2D_TEXT_LONG for a line past REDDO2D_STATEMENT, REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_font_text_imported(const Reddo2dFontTextCfg *args);
// The `length` bytes at `text`, a font text, as the bitmap font of its form onto `text_out`. The answer is
// REDDO2D_READ, or one of these refusals, whose line goes into `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `font`
// - REDDO2D_WORD_COUNT for a key with no value
// - REDDO2D_UNKNOWN for a tag or a key that a binary does not have, or for a record before the `pages`, the `chars` or
//   the `kernings` of its block
// - REDDO2D_NUMBER for a number that does not read
// - REDDO2D_RANGE for a number that its field does not hold, and for a page whose `id` is not its place
// - a refusal of an XML file, REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_font_text_exported(const Reddo2dFontTextCfg *args);

struct Reddo2dFontTextCfg
{
    const char *text;
    // 1 for an export whose XML file keeps the bytes of its text, as that of a map does (map_text.h)
    int keeps;
    unsigned int length;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*imported)(const Reddo2dFontTextCfg *args);
    unsigned int (*exported)(const Reddo2dFontTextCfg *args);
} Reddo2dFontTextNs;
EMBED_TABLE_LAYOUT(Reddo2dFontTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dFontTextNs reddo2d_font_text EMBED_UNUSED = {
    .imported = reddo2d_font_text_imported,
    .exported = reddo2d_font_text_exported,
};

#endif

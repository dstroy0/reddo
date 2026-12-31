// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_text_internal.h: what the text form and the binary form of a font text share: their words, and the entities of a
// value (font_text.c)
#ifndef REDDO2D_FONT_TEXT_INTERNAL_H
#define REDDO2D_FONT_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "font_text.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"

// The first statement of a font text, and its word for each form
#define FONT_TEXT_ROOT "font"
#define FONT_TEXT_LINES "text"
#define FONT_TEXT_BINARY "binary"
// The statement for a value that a text file has with no quotes, where the text needs them. Then the statement for a
// line that has another form than a tag with its attributes
#define FONT_TEXT_BARE "bare"
#define FONT_TEXT_LINE "line"

// the first bytes of a binary, and its version
#define FONT_BINARY_MARK "BMF"
#define FONT_BINARY_VERSION 3u

// The value `value` onto `out` with an entity for each `"` and each `&`
void font_entities_put(VerbaLinea *out, StatementWord value);
// the value `value` onto `out` with the bytes of those entities
void font_plain_put(VerbaLinea *out, StatementWord value);
// the import and the export of font_text.h for a binary
unsigned int font_binary_import(const Reddo2dFontTextCfg *args, const Reddo2dRules *rules);
unsigned int font_binary_export(const Reddo2dFontTextCfg *args, const Reddo2dRules *rules);

#endif

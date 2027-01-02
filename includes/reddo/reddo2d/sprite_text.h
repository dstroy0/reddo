// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sprite_text.h: the sprite text of reddo, a `.sprite` file (sprite_format.md), from and to a file of Aseprite. The
// text has a statement for each chunk of the file, and the pixels of a cel are rows of hex digits.
//
// The ruleset `aseprite` gives the fields of each chunk, and both directions read it (rules.h). The import makes the
// bytes of each chunk again from its statement. A chunk that would not come back the same stays as its bytes. Thus the
// export of a text that no edit changed gives each byte of the file again
#ifndef REDDO2D_SPRITE_TEXT_H
#define REDDO2D_SPRITE_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dSpriteTextCfg Reddo2dSpriteTextCfg;

// The `length` bytes at `text`, a file of Aseprite, as a sprite text onto `text_out`. A note goes onto `notes_out` as
// `<place>: <text>`, with the place of the byte in the file. There is one for each chunk that stays as its bytes. The
// answer is REDDO2D_READ, or one of these refusals, with the place of the byte in `line_out`:
// - REDDO2D_MARKUP for bytes that are not a file of Aseprite
// - REDDO2D_UNREAD for a frame or a chunk that passes the end of the part that holds it
// - REDDO2D_NO_CELL
unsigned int reddo2d_sprite_text_imported(const Reddo2dSpriteTextCfg *args);
// The `length` bytes at `text`, a sprite text, as a file of Aseprite onto `text_out`. The answer is REDDO2D_READ, or
// one of these refusals, whose line goes into `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `sprite`
// - REDDO2D_UNKNOWN for a statement, a key or a word that the format does not have
// - REDDO2D_WORD_COUNT for a key with no value, and REDDO2D_MARKUP for a body with no `end`
// - REDDO2D_NUMBER or REDDO2D_RANGE for a value that does not read or that its field does not hold
// - REDDO2D_RANGE for an image with another count of pixels than its size
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_sprite_text_exported(const Reddo2dSpriteTextCfg *args);

struct Reddo2dSpriteTextCfg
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
    unsigned int (*imported)(const Reddo2dSpriteTextCfg *args);
    unsigned int (*exported)(const Reddo2dSpriteTextCfg *args);
} Reddo2dSpriteTextNs;
EMBED_TABLE_LAYOUT(Reddo2dSpriteTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dSpriteTextNs reddo2d_sprite_text EMBED_UNUSED = {
    .imported = reddo2d_sprite_text_imported,
    .exported = reddo2d_sprite_text_exported,
};

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// godot_text.h: a text file of Godot as a text of reddo, and back (godot_format.md). A `.tscn` is a scene and gives a
// `.scene`, and a `.tres` is a resource and gives a `.resource`.
//
// A section of the file is a statement with its properties inside it. A value has the words of Godot with no brackets
// and no commas. The rulesets `godot1` to `godot3` have the blanks of the versions of Godot (rules.h). The import takes
// the one with the fewest differences, and a statement `blank` has each difference. Thus the export of a text that no
// edit changed gives each byte of the file again
#ifndef REDDO2D_GODOT_TEXT_H
#define REDDO2D_GODOT_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "shadow.h"

// what a file is, by its first section
#define REDDO2D_GODOT_SCENE 0u
#define REDDO2D_GODOT_RESOURCE 1u

typedef struct Reddo2dGodotTextCfg Reddo2dGodotTextCfg;

// The `length` bytes at `text`, a text file of Godot, as a text of reddo onto `text_out`. What the file is goes into
// `root_out`. A note goes onto `notes_out` with the line 0 where an export of the text would not give each byte of the
// file. The answer is REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a file whose first section is not `gd_scene` or `gd_resource`
// - REDDO2D_UNREAD for a file whose brackets or quotes do not close, or a value that Godot does not have
// - REDDO2D_BLOCK for more than GODOT_DEPTH values inside each other
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_godot_text_imported(const Reddo2dGodotTextCfg *args);
// The `length` bytes at `text`, such a text, as a text file of Godot onto `text_out`. What the file is goes into
// `root_out`. The answer is REDDO2D_READ, or one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `format` with a ruleset of Godot
// - REDDO2D_WORD_COUNT for a key with no value, or for words after a value
// - REDDO2D_BLOCK for a block with no `end`, or for more than GODOT_DEPTH of them inside each other
// - REDDO2D_UNKNOWN for a statement that a block does not have
// - REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_godot_text_exported(const Reddo2dGodotTextCfg *args);

struct Reddo2dGodotTextCfg
{
    const char *text;
    unsigned int length;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *root_out;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*imported)(const Reddo2dGodotTextCfg *args);
    unsigned int (*exported)(const Reddo2dGodotTextCfg *args);
} Reddo2dGodotTextNs;
EMBED_TABLE_LAYOUT(Reddo2dGodotTextNs, imported, exported);
EMBED_TABLE_STORAGE Reddo2dGodotTextNs reddo2d_godot_text EMBED_UNUSED = {
    .imported = reddo2d_godot_text_imported,
    .exported = reddo2d_godot_text_exported,
};

#endif

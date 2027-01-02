// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// text_kept.h: a text of reddo that goes to a file and back with the bytes that the file has no place for. Those are
// its comments, its empty lines, its other blanks, and the lines after its end. map_text_kept.c has the statements that
// hold them.
//
// A file of XML or of JSON keeps them by its own export (map_text.h, json_text.h). This is for a format whose comments
// are lines, as those of Godot, Defold and Ren'Py are. Phaser passes by a line that it does not know, and thus
// a `.pct` has them too. They go to the end of the file:
//
//     # reddo.text
//     # add 3 "; made by hand\n"
#ifndef REDDO2D_TEXT_KEPT_H
#define REDDO2D_TEXT_KEPT_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"
#include "statement.h"

// The two calls of a format. `imported` gives the text of a file, and `exported` the file of a text. Both take `args`,
// and both answer REDDO2D_READ or a refusal
typedef struct
{
    const void *args;
    const CellOwner *owner;
    unsigned int (*imported)(const void *args, StatementWord file, Reddo2dShadow *text, Reddo2dShadow *notes);
    unsigned int (*exported)(const void *args, StatementWord text, Reddo2dShadow *file);
} Reddo2dKeptWay;
// A file `file` that keeps the bytes of its text: the same file with none of them, and the statements that have them
typedef struct
{
    StatementWord file;
    StatementWord bare;
    StatementWord statements;
} Reddo2dKept;

typedef struct Reddo2dTextKeptCfg Reddo2dTextKeptCfg;

// The lines for the bytes of the `length` bytes at `text` that its file has no place for, after that file in
// `text_out`. A text that the import of the file gives has none. `mark` begins a comment of the format. With an empty
// one the file has no place for them, and a note goes onto `notes_out`. The answer is that of the import
unsigned int reddo2d_text_kept_put(const Reddo2dTextKeptCfg *args);
// The `length` bytes at `text`, a file with those lines, as the text that it came from onto `text_out`. The notes of
// its import go onto `notes_out`. 1 goes into `taken_out`, or 0 for a file with no such lines and for one that changed.
// Nothing goes out with 0. The answer is that of the import
unsigned int reddo2d_text_kept_taken(const Reddo2dTextKeptCfg *args);

struct Reddo2dTextKeptCfg
{
    const Reddo2dKeptWay *way;
    const char *text;
    unsigned int length;
    const char *mark;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    int *taken_out;
};

typedef struct
{
    unsigned int (*put)(const Reddo2dTextKeptCfg *args);
    unsigned int (*taken)(const Reddo2dTextKeptCfg *args);
} Reddo2dTextKeptNs;
EMBED_TABLE_LAYOUT(Reddo2dTextKeptNs, put, taken);
EMBED_TABLE_STORAGE Reddo2dTextKeptNs reddo2d_text_kept EMBED_UNUSED = {
    .put = reddo2d_text_kept_put,
    .taken = reddo2d_text_kept_taken,
};

#endif

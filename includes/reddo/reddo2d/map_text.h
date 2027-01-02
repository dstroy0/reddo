// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text.h: the map text of reddo, a `.map` file (map_format.md), from and to the file of another program. A
// statement is one element of the map with its keys, and a statement with a body goes to its `end`. The tiles of a
// layer are rows of numbers.
//
// The words are those of Tiled. The ruleset `tiled` maps each statement to an element of TMX, and each key to an
// attribute (rules.h). A text keeps the keys in the order of the file, and each value as the file has it. Thus the
// export of a text that no edit changed gives each byte of the file again.
//
// A file with the line ends of Windows gives a text with them, and it comes back with them (map_text_ends.c). The
// comments and the blanks that an export would not give are statements after the root (map_text_blank.c).
//
// The XML atlas of Starling goes the same way with a ruleset of its own, `starling`, and its text is an atlas text
// (atlas_format.md). The XML file of a bitmap font does so with the ruleset `bmfont` (font_text.h).
//
// The data of a layer holds how the file packs it. The import takes the tiles out, and the export packs them again with
// the choices of zlib (map_data.c)
#ifndef REDDO2D_MAP_TEXT_H
#define REDDO2D_MAP_TEXT_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"

typedef struct Reddo2dMapTextCfg Reddo2dMapTextCfg;

// the program of the file, and thus its ruleset
#define REDDO2D_MAP_TEXT_TILED 0u
#define REDDO2D_MAP_TEXT_STARLING 1u
#define REDDO2D_MAP_TEXT_BMFONT 2u

// What the root of a text is: a map, a tileset or a template of Tiled, an atlas, or a bitmap font. Each is a file of
// its own
#define REDDO2D_MAP_TEXT_MAP 0u
#define REDDO2D_MAP_TEXT_TILESET 1u
#define REDDO2D_MAP_TEXT_TEMPLATE 2u
#define REDDO2D_MAP_TEXT_ATLAS 3u
#define REDDO2D_MAP_TEXT_FONT 4u

// The `length` bytes at `text`, a file of the program `program`, as a text onto `text_out`. A note goes onto
// `notes_out` as `<line>: <text>`, one for each element and each attribute that the ruleset does not have. The text
// keeps them. One more goes there with the line 0 where an export of the text would not give each byte of the file.
//
// The answer is REDDO2D_READ, or one of these refusals, whose line goes into `line_out`:
// - a refusal of the parse of the file (xml.h), or REDDO2D_UNKNOWN for a root that the program does not write
// - REDDO2D_UNKNOWN for data in a form that Tiled does not write, and for a value with a line end in it
// - REDDO2D_NUMBER or REDDO2D_RANGE for data that does not read, or that has another count of tiles
// - REDDO2D_NO_CELL
unsigned int reddo2d_map_text_imported(const Reddo2dMapTextCfg *args);
// The `length` bytes at `text`, such a text, as the file of `program` onto `text_out`, with its root into `root_out`.
// The answer is REDDO2D_READ, or one of these refusals, whose line goes into `line_out`:
// - REDDO2D_NO_HEAD for a text with no root
// - REDDO2D_WORD_COUNT for a key with no value, or a line of `line` with no text
// - REDDO2D_UNKNOWN for a row of tiles or a `line` outside of a body, or an `end` with no body
// - REDDO2D_MARKUP for a body with no `end`
// - a refusal of the tiles, as above
//
// The words after an `end` and the lines after the root are no part of the map, and each gives a note onto `notes_out`.
// With `keeps` at 1 the file ends in a comment with the bytes of the text that it has no place for (map_text_kept.c).
// The import then gives the same text again
//
// `version` is the version of the program that the file is for, as `1.8`. Then the ruleset of that version gives each
// word, and `notes_out` takes a note for each thing that the version does not have. EMBED_NULL gives the words of the
// text, and thus each byte of the file again. More refusals are then REDDO2D_NAME_UNKNOWN for a version with no
// ruleset, and REDDO2D_UNKNOWN for a thing that the version cannot hold
unsigned int reddo2d_map_text_exported(const Reddo2dMapTextCfg *args);
// The versions that the rulesets of `name` are for, as `tiled` or `tiled_json`, onto `words_out` in their order, with a
// comma between two of them. 1 where `version` is one of them
int reddo2d_map_text_versions(const Reddo2dMapTextCfg *args);
// With `out` the two calls above write through that line in place of `text_out`, which is then EMBED_NULL. No cell has
// the whole output. They answer REDDO2D_UNKNOWN for what needs all of it: the line ends of Windows, the blanks of a
// file, and the comment at its end. Such an import puts no statement for the blanks, and such an export keeps no
// comment
//
// 1 where the import of `text` gives the `file_length` bytes at `file`, and the same for the export. Each goes over its
// output a stage at a time (map_text_ends.c)
int reddo2d_map_text_import_gives(const Reddo2dMapTextCfg *args);
int reddo2d_map_text_export_gives(const Reddo2dMapTextCfg *args);

struct Reddo2dMapTextCfg
{
    const char *text;
    unsigned int length;
    unsigned int program;
    const char *version;
    int keeps;
    const char *name;
    VerbaLinea *words_out;
    PlatformText *text_out;
    VerbaLinea *out;
    const char *file;
    unsigned int file_length;
    PlatformText *notes_out;
    const CellOwner *owner;
    unsigned int *root_out;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*imported)(const Reddo2dMapTextCfg *args);
    unsigned int (*exported)(const Reddo2dMapTextCfg *args);
    int (*versions)(const Reddo2dMapTextCfg *args);
    int (*import_gives)(const Reddo2dMapTextCfg *args);
    int (*export_gives)(const Reddo2dMapTextCfg *args);
} Reddo2dMapTextNs;
EMBED_TABLE_LAYOUT(Reddo2dMapTextNs, imported, exported, versions, import_gives, export_gives);
EMBED_TABLE_STORAGE Reddo2dMapTextNs reddo2d_map_text EMBED_UNUSED = {
    .imported = reddo2d_map_text_imported,
    .exported = reddo2d_map_text_exported,
    .versions = reddo2d_map_text_versions,
    .import_gives = reddo2d_map_text_import_gives,
    .export_gives = reddo2d_map_text_export_gives,
};

#endif

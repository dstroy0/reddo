// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_internal.h: what the import and the export of a map text share. That is the words of the text that are no
// element, and the finds in the ruleset of the program (map_text_export.c)
#ifndef REDDO2D_MAP_TEXT_INTERNAL_H
#define REDDO2D_MAP_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/base64/base64.h"
#include "codecs/blake3/blake3.h"
#include "map_data.h"
#include "map_internal.h"
#include "map_text.h"
#include "rules.h"
#include "statement.h"

// The words of a map text that are no element. MAP_TEXT_BODY ends a statement with a body, and MAP_TEXT_END ends the
// body. MAP_TEXT_LINE is a line of the text of an element. MAP_TEXT_ATLAS is the root of an atlas, and
// MAP_TEXT_FONT is that of a bitmap font. MAP_TEXT_DOCTYPE is
// the line before the root of a file with a DOCTYPE, and MAP_TEXT_DOCTYPE_FILE is that line in the file
#define MAP_TEXT_BODY ":"
#define MAP_TEXT_END "end"
#define MAP_TEXT_LINE "line"
#define MAP_TEXT_ATLAS "atlas"
#define MAP_TEXT_FONT "font"
#define MAP_TEXT_DOCTYPE "doctype"
#define MAP_TEXT_DOCTYPE_FILE "<!DOCTYPE map SYSTEM \"http://mapeditor.org/dtd/1.0/map.dtd\">"

// The statements after the root of a text: the blanks of one depth, and the bytes between two words of the file
// (map_text_blank.c)
#define MAP_TEXT_INDENT "indent"
#define MAP_TEXT_BLANK "blank"

// The key of `data` with the system that a gzip file names in its head, and the first bytes of the file that hold that
// head. Then the system of an export with no such key. 255 is a system that the file does not name (RFC 1952)
#define MAP_TEXT_SYSTEM_KEY "system"
#define MAP_TEXT_GZIP_HEAD 12u
#define MAP_TEXT_SYSTEM 255u

// the word of the lines that keep the packed tiles of a file, in the table of words of the ruleset
#define MAP_TEXT_PACKED 0u

// The ruleset of the program `program` into `rules`, whose cell goes into `cell` for the caller to give back. With
// `version` it is the ruleset of that version, and EMBED_NULL is the ruleset that reads each file. The answer is
// REDDO2D_READ, or a refusal of the ruleset
unsigned int map_text_rules(unsigned int program, const char *version, Reddo2dRules *rules, void **cell,
                            const CellOwner *owner);
// The name of the ruleset `name` for the version `version`, as `1.8`, into `out` of REDDO2D_RULE_BYTES. The answer is
// REDDO2D_READ, or REDDO2D_NAME_UNKNOWN for a word that is no version
unsigned int map_text_version_name(const char *name, const char *version, char *out);
// The record of the element `word`, or of the statement `word` where `element` is 0. EMBED_NULL is none
const Reddo2dRuleRecord *map_text_record(const Reddo2dRules *rules, StatementWord word, int element);
// The row of the record `record` for the attribute `word`, or for the key `word` where `attribute` is 0. EMBED_NULL is
// none, also for a record of EMBED_NULL
const Reddo2dRule *map_text_row(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, StatementWord word,
                                int attribute);
// The import and the export of map_text.h for a text whose line ends are line feeds alone
unsigned int map_text_import(const Reddo2dMapTextCfg *args);
unsigned int map_text_export(const Reddo2dMapTextCfg *args);
// the same export with the words of the version of `args` (map_text_version.c)
unsigned int map_text_versioned(const Reddo2dMapTextCfg *args);
// the code of the root `word` of a map text, REDDO2D_NONE for a word that is no root
unsigned int map_text_root(StatementWord word);
// The code of the root `word` of a file of the ruleset `rules`, or of its text where `element` is 0. REDDO2D_NONE is
// for a word that is no root of that program
unsigned int map_text_rooted(const Reddo2dRules *rules, StatementWord word, int element);
// The statements for the bytes between the words of the file `file` that an export `made` does not give, onto `out`.
// The answer is 0 where the words are not the same
int map_blanks_found(StatementWord file, StatementWord made, VerbaLinea *out);
// the export `made` onto `out`, with the bytes that the statements `statements` give between its words
void map_blanks_put(StatementWord statements, StatementWord made, VerbaLinea *out);
// whether the line `line` is the first of the statements after the root of a text
int map_past_root(StatementLine line);
// The hash of the map text `text` up to its first statement after the root, into the BLAKE3_BYTES bytes at `hash`
void map_file_hash(StatementWord text, unsigned char *hash);
// the whole file `file` as statements after the root of the text with the hash `hash`
void map_file_put(StatementWord file, const unsigned char *hash, VerbaLinea *out);
// The file that the statements `statements` keep for the text `text` before them, onto `out`. The answer is 0 where
// they have none, or where the text is another one now
int map_file_kept(StatementWord text, StatementWord statements, VerbaLinea *out);
// the bytes `bytes` in the letters of a statement, in double quotes
void map_quoted_put(VerbaLinea *out, StatementWord bytes);
// the bytes `bytes` of a file as a value of a text, with each double quote as its entity
void map_bare_put(VerbaLinea *out, StatementWord bytes);
// the letters `bytes` of a statement as the bytes of a file
void map_unquoted_put(VerbaLinea *out, StatementWord bytes);

// the level of zlib that the map names by the word `value`, and `level` for a number that is no level
unsigned int map_text_level(StatementWord value, unsigned int level);
// The packed tiles `data` of a file as lines of the statement `word` onto `out`, each after `blanks` blanks. There is
// no line where a pack of `packed` gives the same bytes. `data` can have the escapes of a JSON text. The answer is
// REDDO2D_READ, or a refusal of the pack
unsigned int map_packed_lines_put(const MapPacked *packed, StatementWord data, const char *word, unsigned int blanks,
                                  VerbaLinea *out);
// The packed tiles that the statements `lines` keep onto `out`, and 1 into `kept`, where they are the tiles of
// `packed`. With other tiles nothing goes out. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
unsigned int map_packed_lines_kept(const MapPacked *packed, StatementWord lines, VerbaLinea *out, int *kept);

#endif

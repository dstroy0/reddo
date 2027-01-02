// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_internal.h: what the import and the export of a map text share. That is the words of the text that are no
// element, and the finds in the ruleset of the program (map_text_export.c)
#ifndef REDDO2D_MAP_TEXT_INTERNAL_H
#define REDDO2D_MAP_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/base64/base64.h"
#include "map_data.h"
#include "map_internal.h"
#include "map_text.h"
#include "rules.h"
#include "statement.h"

// the mark at the end of a statement with a body. The words of a map text that are no element are in map_words.rrs
#define MAP_TEXT_BODY ":"

// The first bytes of a gzip file that hold its head, which names a system. Then the system of an export with no key
// `system`. 255 is a system that the file does not name (RFC 1952)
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
// The line of a file with a DOCTYPE, from the record `doctype` of the ruleset `rules`. It has no bytes for a program
// with no such line
StatementWord map_text_doctype(const Reddo2dRules *rules);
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
// Whether the line `line` ends with the mark of a body. Then the bodies that the text has inside each other at most
int map_text_opens(StatementLine line);
unsigned int map_text_bodies(const char *text, unsigned int length);
// whether the line `line` is the first of the statements after the root of a text
int map_past_root(StatementLine line);
// the bytes `bytes` in the letters of a statement, and then the same in double quotes
void map_letters_put(VerbaLinea *out, StatementWord bytes);
void map_quoted_put(VerbaLinea *out, StatementWord bytes);
// A note for each line of the text of `args` with words past an `end`, and for each line after the root. Those are no
// part of the map
void map_past_noted(const Reddo2dMapTextCfg *args);
// the value `value` of a key after its blank, in double quotes where it needs them
void map_value_put(VerbaLinea *out, StatementWord value);
// the bytes `bytes` of a file as a value of a text, with each double quote as its entity
void map_bare_put(VerbaLinea *out, StatementWord bytes);
// the letters `bytes` of a statement as the bytes of a file
void map_unquoted_put(VerbaLinea *out, StatementWord bytes);

// The two calls of a format whose file keeps the bytes of its text. `imported` gives the text of a file, and `exported`
// the file of a text with the bytes that it keeps. Both take `args`, and both answer REDDO2D_READ or a refusal
typedef struct
{
    const void *args;
    const CellOwner *owner;
    unsigned int (*imported)(const void *args, StatementWord file, PlatformText *text, PlatformText *notes);
    unsigned int (*exported)(const void *args, StatementWord text, PlatformText *file);
} MapKeptWay;
// A file `file` that keeps the bytes of its text: the same file with none of them, and the statements that have them
typedef struct
{
    StatementWord file;
    StatementWord bare;
    StatementWord statements;
} MapKept;
// The statements that make the text `text` of the import of its file `file`, onto `out`. A text that the import gives
// has none. The answer is that of the import
unsigned int map_kept_found(const MapKeptWay *way, StatementWord text, StatementWord file, PlatformText *out);
// The text of the file `kept` with the bytes of its statements onto `text_out`, and the notes of its import onto
// `notes_out`. 1 goes into `taken` where the export gives the file again, and nothing goes out with 0. The answer is
// that of the import
unsigned int map_kept_taken(const MapKeptWay *way, const MapKept *kept, PlatformText *text_out, PlatformText *notes_out,
                            int *taken);
// The comment of XML with the statements `statements` onto `out`, and nothing for none
void map_kept_comment_put(VerbaLinea *out, StatementWord statements);
// Whether the file `file` ends in such a comment. Its parts then go into `kept`
int map_kept_split(StatementWord file, MapKept *kept);
// The comment of the bytes that the text of `args` has and its file does not, after the file that `text_out` has from
// the byte `from` on (map_text_kept.c). A text that the import of the file gives has none. The answer is REDDO2D_READ,
// or a refusal
unsigned int map_kept_put(const Reddo2dMapTextCfg *args, unsigned long long from);
// The import of a file with that comment. 1 goes into `taken` where the text has the bytes of the comment, and nothing
// goes out with 0. The answer is that of the import
unsigned int map_kept_import(const Reddo2dMapTextCfg *args, int *taken);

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

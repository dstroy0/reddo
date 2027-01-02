// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_internal.h: what the import, the export and the writer of JSON share (json_text.h). The sheets of the pixel
// studio go out by the same tree (pixel_sheet_data.c).
//
// Both directions meet in one tree. The import reads the JSON into it, and the export builds it from the statements.
// The writer then puts the tree out in the lines of the program that the ruleset names
#ifndef REDDO2D_JSON_TEXT_INTERNAL_H
#define REDDO2D_JSON_TEXT_INTERNAL_H
#include "json_text.h"
#include "rules.h"
#include "statement.h"
#include "xml.h"

// The kinds of a node. A value is a number, `true`, `false` or `null` as the file has it. Numbers are a list of numbers
// alone, whose text is one piece. Packed is such a list that the file has as runs.
//
// A template is a string of the ruleset. In it, `*` is the text of the node before it, and `@` is the name of the root.
// A base is the last part of the path in the node after it, with no end
#define JSON_VALUE 0u
#define JSON_STRING 1u
#define JSON_NUMBERS 2u
#define JSON_OBJECT 3u
#define JSON_LIST 4u
#define JSON_PACKED 5u
#define JSON_TEMPLATE 6u
#define JSON_BASE 7u

// the objects and the lists inside each other at most
#define JSON_DEPTH 48u
// the numbers of a list that one word of a statement holds at most
#define JSON_WORD_NUMBERS 16u
// the least run of equal tiles that a packed list has as a run, measured on the public files of GameMaker
#define JSON_RUN 3u
// the numbers in one row of the text of a list with no columns
#define JSON_ROW 32u
// the numbers from where a list is a long one for the writer of LDtk
#define JSON_LONG 50u
// the members of an object with no record on one line of the text at most
#define JSON_WORDS_PLAIN 64u

// The characters of a number, and those between two numbers
#define JSON_NUMBER_BYTES "+-.0123456789eE"
#define JSON_BETWEEN " ,\t\r\n"

// the marks of JSON
#define JSON_MARKS "{}[],:"
// the words of the text that the ruleset does not give
#define JSON_FORMAT "format"
#define JSON_BLANK "blank"
#define JSON_END "end"
#define JSON_BODY ":"
#define JSON_ITEM "item"
#define JSON_SET "set"
#define JSON_WORD_LIST "list"
#define JSON_WORD_OBJECT "object"

// A node of a tree, in the order of the file. `key` is its name in the object that holds it. `text` is its value, with
// no quotes. `next` is the node after its last child.
//
// `rule` is its member in the ruleset, and `record` the record of an object. `fits` is 1 for an object whose members
// are those of its record, in their order. A ruleset with the `order` of the file takes them in any order
typedef struct
{
    unsigned int kind;
    unsigned int next;
    unsigned int count;
    unsigned int fits;
    StatementWord key;
    StatementWord text;
    const Reddo2dRule *rule;
    const Reddo2dRuleRecord *record;
} JsonNode;

// A tree. With no cell in `nodes` a build counts its nodes alone. `entities` is 1 for a tree of a text, whose strings
// have `&quot;` for a quote. `root_name` is the name of the root for a template
typedef struct
{
    JsonNode *nodes;
    unsigned int count;
    unsigned int room;
    int entities;
    StatementWord root_name;
} JsonTree;

// How a file goes out: its ruleset, the owner of its cells, and which of the two layouts of a member it has. `lead` and
// `tail` are its line ends before and after the root. `mark` is 1 for a file that begins with the mark of UTF-8, and
// `crlf` is 1 for one whose lines end as those of Windows
typedef struct
{
    const Reddo2dRules *rules;
    const CellOwner *owner;
    unsigned int variant;
    unsigned int lead;
    unsigned int tail;
    unsigned int mark;
    unsigned int crlf;
} JsonForm;

// The variant of a JSON file of Tiled that JavaScript wrote, with 2 blanks for each depth
#define BRACE_TWO 2u
// Whether that variant of a file is one of Tiled, which puts a backslash before each slash
int json_brace_slashed(unsigned int variant);

// A word of a value: its kind, JSON_VALUE, JSON_STRING, JSON_NUMBERS, JSON_OBJECT or JSON_LIST, and its text. The last
// two are empty
typedef struct
{
    unsigned int kind;
    StatementWord text;
} JsonWord;

// the ruleset at the place `at` of the program `program`, EMBED_NULL after its last one
const char *json_text_ruleset(unsigned int program, unsigned int at);
// what a root with the record `name` is, one of REDDO2D_JSON_MAP to REDDO2D_JSON_ASSET
unsigned int json_text_root(const char *name);

// the word `word` of a statement or of a ruleset as a value. A word in quotes is a string
JsonWord json_word_read(StatementWord word);
// the default of the member `rule`, whose word is a value or a template
JsonWord json_word_default(const Reddo2dRule *rule);
// whether the terminated word `other` is the word `word`
int json_word_is(StatementWord word, const char *other);
// The string `text` of a tree onto `out` as JSON has it. `entities` is 1 for the string of a text, whose quotes and
// signs
// `&` are entities
void json_string_put(VerbaLinea *out, StatementWord text, int entities);
// whether the text has the members of each object in the order of the file
int json_ordered(const Reddo2dRules *rules);
// Whether the member `rule` of the ruleset can be an object whose members are its items, each with its name. The
// atlases have such objects
int json_named(const Reddo2dRules *rules, const Reddo2dRule *rule);
// The count of the numbers of `text`, and the next of them from the place `at` on. The place after it goes into `at`,
// and a length of 0 is the end
unsigned int json_numbers_counted(StatementWord text);
StatementWord json_number_next(StatementWord text, unsigned int *at);

// The record of the name `name` or of the type `type` of the file, EMBED_NULL for none
const Reddo2dRuleRecord *json_record_named(const Reddo2dRules *rules, const char *name);
const Reddo2dRuleRecord *json_record_typed(const Reddo2dRules *rules, StatementWord type);
// the member `member` of the record `record`, EMBED_NULL for none
const Reddo2dRule *json_member(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, StatementWord member);

// The place of the member `key` in the object at `at` of `tree`, REDDO2D_NONE for none
unsigned int json_child(const JsonTree *tree, unsigned int at, const char *key);
// a node of the kind `kind` at the end of `tree`: its place
unsigned int json_node_put(JsonTree *tree, unsigned int kind, StatementWord key, StatementWord text);
// the children of the node at `at` end here, `count` of them
void json_node_ended(JsonTree *tree, unsigned int at, unsigned int count);
// The record and the member of each node of `tree` by the ruleset, and then whether each object fits its record
void json_tree_ruled(JsonTree *tree, const Reddo2dRules *rules);

// The tree `tree` in the form `form` onto `out`. With a `limit` above 0 the write stops after that many bytes
void json_tree_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit);

// the tree `tree` in the lines of Tiled, with the same `limit`, for a ruleset with `print braces`
void json_brace_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit);
// the tree `tree` in the lines of an atlas, with the same `limit`, for a ruleset with `print sheet`
void json_sheet_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit);

// The property list of `args` into `tree`, whose cell goes into `cell` for the caller to give back. The answer is
// REDDO2D_READ, or a refusal with its line in `line_out`
unsigned int json_plist_read(const Reddo2dJsonTextCfg *args, JsonTree *tree, JsonNode **cell);
// The string `text` of a tree of a property list onto `out` as the file has it, for `entities` as in the call above
void json_plist_string_put(VerbaLinea *out, StatementWord text, int entities);
// the tree `tree` in the lines of a property list, with the same `limit`, for a ruleset with `print sheet 2`
void json_plist_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit);
#define JSON_SHEET_PLIST 2.0
// the `print sheet` of the lines of RPG Maker (json_text_tree.c)
#define JSON_SHEET_LINES 3.0

// The statements for the blanks of the file `file` that are not those of `made`, the same JSON as its ruleset has it,
// onto `out` (json_text_blank.c). `marks` has the marks of the format. 1, or 0 for two files with other words
int json_blanks_found(StatementWord file, StatementWord made, const char *marks, VerbaLinea *out);
// The tree `tree` in the form `form` as its file onto `out`, with the lines `blanks` of its text for its blanks. The
// answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_TOO_LARGE for a file past the bound of `out`
unsigned int json_file_put(const JsonForm *form, const JsonTree *tree, StatementWord blanks, Reddo2dShadow *out);
// the JSON `made` onto `out` with the blanks that the lines of `statements` give it
void json_blanks_put(StatementWord statements, StatementWord made, const char *marks, VerbaLinea *out);

// The file `file` of the text of `args` onto its output. A member of its root has the bytes of the text that the file
// has no place for (json_text_kept.c). The answer is REDDO2D_READ, or a refusal
unsigned int json_kept_put(const Reddo2dJsonTextCfg *args, StatementWord file);
// The import of a file with that member. 1 goes into `taken` where the text has the bytes of the member, and nothing
// goes out with 0. The answer is that of the import
unsigned int json_kept_import(const Reddo2dJsonTextCfg *args, int *taken);

// A text of a JSON file as its tree, with the ruleset and the two cells that both lie in. `blanks` has the lines of the
// text for the blanks of the file, empty for none
typedef struct
{
    Reddo2dRules rules;
    void *rules_cell;
    JsonTree tree;
    StatementWord blanks;
    JsonForm form;
} JsonBuilt;

// The text of `args` as its tree into `built`, with what its root is in `root_out`. The answer is that of the export
// (json_text.h). A refusal leaves no cell
unsigned int json_text_built(const Reddo2dJsonTextCfg *args, JsonBuilt *built);
// the cells of `built` back to `owner`
void json_text_built_ended(JsonBuilt *built, const CellOwner *owner);

#endif

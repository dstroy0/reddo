// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules.h: the read of a reddo ruleset, a `.rrs` file. A ruleset maps the file of another program to the skeleton of
// reddo2d. The import and the export of that file both read it. Thus no source of C holds a member, a sign or a
// default of that program. Each version of a file format has a ruleset of its own.
//
// The first line is `rrs 1`. A line that begins with `#` is a comment. Each other line is a statement of these:
// - `ruleset <name>` and `version <version>`, before the first record.
// - `handles none`, for a binary that gives no count of the handles of a timeline.
// - `before <build> <name>`, for the ruleset that a build of the version below that one takes.
// - `layout columns <count>` or `layout members <count>`, for the longest line and the most members of an object that
//   the file has on one line.
// - `record <name>` with `at <member>`, `or <member>` and `type <word>`, each where the record has one.
// - `row <member> <key> <kind>` with `negate true`, `default <value>`, `from <member>`, `away <number>`,
//   `or <member>`, `always true` and `given true`.
// - A row of the kind `number` or `bound` takes `least <number>`, `most <number>` and `whole true`, the limits of its
//   value in a text. A `bound` is a number, or the name of a variable that has it.
// - A row with `placed true` is a word that a statement has by its place, with no key before it.
// - `list <member> <key>` with `negate odd` and `scale <number>`.
// - A row, a list and a field take `nonessential true` for a value that only the editor of the other program reads.
// - A row with `always true` takes `until <build>`, where only a build below that one has the row each time.
// - A row and a list take `pointed <build>`, where a whole number has a point and a 0 from that build of the version
// on.
// - `timeline <member> <verb>` with `curves <count>` and `mapped true`. The rows after it are the rows of its keys.
// - `curve <member> <form>` for the curve of a key, of the form `absolute` or `share`.
// - `nop <key>` for a thing that changes no picture, and `err <key>` for a thing that the file cannot hold.
// - `skip <member>` for a member that changes nothing, and `refuse <member>` for one that reddo2d does not hold.
// - `hold <record>` for the place of a record among the rows of the record that holds it.
//
// A JSON file of a game engine has these statements (json_text.h):
// - `typed <member>` for the member that names the type of an object. `at` of a record is then that type, and its
//   `in <member>` is the list that it goes into.
// - `print` with `indent`, `tabs`, `gap`, `last`, `depth`, `items`, `numbers`, `empties`, `fit`, `wide`, `order` and
//   `braces` and `sheet`, each with a number.
// - `member <member> <kind>` with `key <key>`, `in <record>`, `default <value>`, `same <member>`, `columns <member>`,
//   `path <template>`, `given true`, `print <layout>` and `other <layout>`. The members are in the order of the file.
//   One with `given true` can be away. `other` is its layout in a variant of the file that has the bit `bit <number>`.
// - A member of a file with a form in XML too takes `made <source>`, where its value comes from in that form. `named
//   <name>` is its name there, and `a/b` is a `b` inside an `a`. `as <kind>` is `string`, `number`, `truth` or `color`.
//   `else <value>` is the value where the source has none, and with no `else` the member stays out. It also stays out
//   where the element has the attribute of `unless <attribute>`. With `given true` the `else` is the value of a source
//   that has one.
// - A member of the kind `object` with the source `items`, `properties` or `types` has a member for each thing.
//   The name of the member is the key of that thing. `in <element>` takes the properties of each such element.
// - A record with `bare <attribute>` gives no `else` for an element with that attribute, and leaves no `default` out.
//   A member with `whole true` gives each `else` of its element all the same.
// - A record with `body true` has a body each time, and one with `lone <member>` has none for a thing with that member.
//
// A ruleset for the commands of another program has blocks of lines (rpgmaker_rule.c). `begin` opens a block, and `end`
// closes it. Each line of a block has blanks before it, and it is a line of a `.game`. Its names of a row take the
// value of that row. `begin <key> <value>...` is a block for a command whose rows have those values.
//
// A ruleset for one version of Tiled has such blocks too (map_text_version.c). `begin <key> <value>` is a template for
// a statement that the version does not have. Each line of it is a statement for each thing inside that one.
//
// A format with a binary has its bytes in records of the name `bytes`, and `at` is then the name of the record whose
// bytes they are. The statements of such a record are these, and the ruleset of Spine 4.3 gives what each word means:
// - `field <member> <form>` with `when <bits>`, `with <member>`, `in <record>`, `default <value>`, `first false`,
//   `apart true`, `vertices <number>`, `more <number>` and `part <number>`.
// - `flag <member> <bits> <test>`, `code <word> <number>` and `keys <member> <number>`.
//
// A first pass counts the records and the rules. The caller takes one cell at the bytes of those counts, and the lay of
// the cell gives each table its place (rules.c)
#ifndef REDDO2D_RULES_H
#define REDDO2D_RULES_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "program/bundle/bundled_file.h"
#include "reddo2d.h"
#include "statement.h"

typedef struct Reddo2dRulesCfg Reddo2dRulesCfg;

// the bytes of a word of a ruleset, its end among them
#define REDDO2D_RULE_BYTES 64u

// the statements that a rule comes from
#define REDDO2D_RULE_ROW 0u
#define REDDO2D_RULE_LIST 1u
#define REDDO2D_RULE_TIMELINE 2u
#define REDDO2D_RULE_NOP 3u
#define REDDO2D_RULE_ERR 4u
#define REDDO2D_RULE_SKIP 5u
#define REDDO2D_RULE_REFUSE 6u
#define REDDO2D_RULE_CURVE 7u
#define REDDO2D_RULE_FIELD 8u
#define REDDO2D_RULE_FLAG 9u
#define REDDO2D_RULE_CODE 10u
#define REDDO2D_RULE_MEMBER 13u
#define REDDO2D_RULE_BEGIN 14u
#define REDDO2D_RULE_END 15u
#define REDDO2D_RULE_LINE 16u

// The kinds of a member of a JSON file, in the order of their words. A value goes on the line of its object. An object
// and a list have a body, and the members of a flat object go with those of the object that holds it. Rows are numbers,
// and packed rows are the runs of GameMaker.
//
// A reference is an object with a name and a path, whose path comes from the template `path`. A folder is one whose
// name is the last part of its path
#define REDDO2D_JSON_VALUE 0u
#define REDDO2D_JSON_OBJECT 1u
#define REDDO2D_JSON_FLAT 2u
#define REDDO2D_JSON_LIST 3u
#define REDDO2D_JSON_ROWS 4u
#define REDDO2D_JSON_PACKED 5u
#define REDDO2D_JSON_REFERENCE 6u
#define REDDO2D_JSON_FOLDER 7u

// The layouts of a member in its file, in the order of their words. `line` has a list on one line, and `lines` an
// object with a line for each member. `column` has a line for each number, and `rows` a line with no blank for each
// row. `blank` has blanks inside its brackets, and `wide` has 5 blanks before its value. `real` is a number of a
// property list that is a `real` with no point too
#define REDDO2D_LAYOUT_NONE 0u
#define REDDO2D_LAYOUT_LINE 1u
#define REDDO2D_LAYOUT_LINES 2u
#define REDDO2D_LAYOUT_COLUMN 3u
#define REDDO2D_LAYOUT_ROWS 4u
#define REDDO2D_LAYOUT_BLANK 5u
#define REDDO2D_LAYOUT_WIDE 6u
#define REDDO2D_LAYOUT_REAL 7u

// Where a member comes from in the XML form of its file, in the order of their words (map_json.c). It can come from an
// attribute, an attribute of the image, or the type of its record. It can be an element inside, or a list of them.
//
// Then come a truth for an element that is there, its points, its text and its properties. Then come the tiles of a
// layer, their encoding, and its chunks. The next four are the start and the size of a layer. Last are the numbers
// of an attribute, and the corners of a tile
#define REDDO2D_MADE_NONE 0u
#define REDDO2D_MADE_ATTRIBUTE 1u
#define REDDO2D_MADE_IMAGE 2u
#define REDDO2D_MADE_TYPE 3u
#define REDDO2D_MADE_CHILD 4u
#define REDDO2D_MADE_ITEMS 5u
#define REDDO2D_MADE_LAYERS 6u
#define REDDO2D_MADE_SHAPE 7u
#define REDDO2D_MADE_POINTS 8u
#define REDDO2D_MADE_TEXT 9u
#define REDDO2D_MADE_PROPERTIES 10u
#define REDDO2D_MADE_TILES 11u
#define REDDO2D_MADE_CODING 12u
#define REDDO2D_MADE_CHUNKS 13u
#define REDDO2D_MADE_LEFT 14u
#define REDDO2D_MADE_TOP 15u
#define REDDO2D_MADE_WIDE 16u
#define REDDO2D_MADE_HIGH 17u
#define REDDO2D_MADE_NUMBERS 18u
#define REDDO2D_MADE_CORNERS 19u
// Those of a file of JSON as a text (map_convert_tiled.c): an element that has members, and the items of the thing
// itself. Then come a statement from the same thing, a list whose items can have their numbers as names, and the lines
// of a text
#define REDDO2D_MADE_FILLED 20u
#define REDDO2D_MADE_OWN 21u
#define REDDO2D_MADE_SAME 22u
#define REDDO2D_MADE_NUMBERED 23u
#define REDDO2D_MADE_LINES 24u
// Those of a JSON file of Tiled before version 1.2, and the colors of a wang id from its hex number
#define REDDO2D_MADE_TYPES 25u
#define REDDO2D_MADE_NIBBLES 26u
// what such a value is, in the order of their words. A color has a `#` before it
#define REDDO2D_AS_STRING 0u
#define REDDO2D_AS_NUMBER 1u
#define REDDO2D_AS_TRUTH 2u
#define REDDO2D_AS_COLOR 3u

// The numbers of `print`, in the order of their words. First are the blanks and the tabs of a depth. The gap after a
// name is 0 for none, 1 for an object on lines alone, and 2 for each. Then comes 1 for a comma after the last member.
//
// An object goes on one line from the depth on. Items are 1 for a list whose objects each go on one line.
// Then come the numbers in a row, and 1 for empty brackets on three lines. Then comes the size of an object that goes
// on one line, as LDtk works it out. Then come the bytes from where a line of numbers ends, 0 for a count of them.
//
// Then comes 1 for a text with the members of each object in the order of the file. Then comes 1 for the lines of Tiled
// (json_text_brace.c). Last is 1 for the lines of an atlas (json_text_sheet.c), and 2 for
// those of a property list (json_text_plist.c)
#define REDDO2D_PRINT_INDENT 0u
#define REDDO2D_PRINT_TABS 1u
#define REDDO2D_PRINT_GAP 2u
#define REDDO2D_PRINT_LAST 3u
#define REDDO2D_PRINT_DEPTH 4u
#define REDDO2D_PRINT_ITEMS 5u
#define REDDO2D_PRINT_NUMBERS 6u
#define REDDO2D_PRINT_EMPTIES 7u
#define REDDO2D_PRINT_FIT 8u
#define REDDO2D_PRINT_WIDE 9u
#define REDDO2D_PRINT_ORDER 10u
#define REDDO2D_PRINT_BRACES 11u
#define REDDO2D_PRINT_SHEET 12u
#define REDDO2D_PRINT_VALUES 13u
// The variant of a file with no blank and no line end. Each variant below it is a set of bits, and the `bit` of a
// member tells which one gives its second layout
#define REDDO2D_PRINT_SMALL 8u
#define REDDO2D_RULE_KEYS 11u
#define REDDO2D_RULE_HOLD 12u

// the forms of a field, which are the kinds of its rule, in the order of their words
#define REDDO2D_FIELD_TEXT 0u
#define REDDO2D_FIELD_STRING 1u
#define REDDO2D_FIELD_REF 2u
#define REDDO2D_FIELD_COUNT 3u
#define REDDO2D_FIELD_SIGNED 4u
#define REDDO2D_FIELD_BYTE 5u
#define REDDO2D_FIELD_TRUTH 6u
#define REDDO2D_FIELD_LONG 7u
#define REDDO2D_FIELD_FLOAT 8u
#define REDDO2D_FIELD_PART 9u
#define REDDO2D_FIELD_INVERSE 10u
#define REDDO2D_FIELD_CODE 11u
#define REDDO2D_FIELD_JOINED 12u
#define REDDO2D_FIELD_COLOR 13u
#define REDDO2D_FIELD_DARK 14u
#define REDDO2D_FIELD_RGB 15u
#define REDDO2D_FIELD_PLACE 16u
#define REDDO2D_FIELD_PLACES 17u
#define REDDO2D_FIELD_FLOATS 18u
#define REDDO2D_FIELD_COUNTS 19u
#define REDDO2D_FIELD_COUNTED 20u
#define REDDO2D_FIELD_SIZE 21u
#define REDDO2D_FIELD_VERTICES 22u
#define REDDO2D_FIELD_RECORD 23u
#define REDDO2D_FIELD_RECORDS 24u
#define REDDO2D_FIELD_CURVE 25u
#define REDDO2D_FIELD_HANDLES 26u
#define REDDO2D_FIELD_STRINGS 27u
#define REDDO2D_FIELD_TIMELINES 28u
#define REDDO2D_FIELD_NONESSENTIAL 29u
#define REDDO2D_FIELD_TYPED 30u
#define REDDO2D_FIELD_GATHERED 31u
#define REDDO2D_FIELD_MAPS 32u
#define REDDO2D_FIELD_SCALED 33u
#define REDDO2D_FIELD_SKINNED 34u
#define REDDO2D_FIELD_OWN 35u
#define REDDO2D_FIELD_FOLLOWERS 36u
#define REDDO2D_FIELD_SIGN 37u
#define REDDO2D_FIELD_BARE 38u
#define REDDO2D_FIELD_SHORTS 39u
#define REDDO2D_FIELD_SHARE 40u
#define REDDO2D_FIELD_HULL 41u
#define REDDO2D_FIELD_LEADING 42u
#define REDDO2D_FIELD_AMOUNT 43u
// the forms of the fields of a file of Aseprite, as its ruleset gives them
#define REDDO2D_FIELD_UINT8 44u
#define REDDO2D_FIELD_INT16 45u
#define REDDO2D_FIELD_UINT16 46u
#define REDDO2D_FIELD_INT32 47u
#define REDDO2D_FIELD_UINT32 48u
#define REDDO2D_FIELD_FIXED32 49u
#define REDDO2D_FIELD_NAME16 50u
#define REDDO2D_FIELD_ZERO 51u
#define REDDO2D_FIELD_RGBA32 52u
#define REDDO2D_FIELD_RGB24 53u
#define REDDO2D_FIELD_UUID 54u
#define REDDO2D_FIELD_BLOB32 55u
#define REDDO2D_FIELD_MANY16 56u
#define REDDO2D_FIELD_MANY32 57u
#define REDDO2D_FIELD_COUNT32 58u
#define REDDO2D_FIELD_LISTED 59u
#define REDDO2D_FIELD_RANGED 60u
#define REDDO2D_FIELD_LAST32 61u
#define REDDO2D_FIELD_PACKED8 62u
#define REDDO2D_FIELD_RAW 63u
#define REDDO2D_FIELD_PIXELS 64u
#define REDDO2D_FIELD_TILES 65u
#define REDDO2D_FIELD_TILESET 66u
#define REDDO2D_FIELD_PROPERTIES 67u
// a text with a byte of 0 after it, as a bitmap font has it
#define REDDO2D_FIELD_NAME0 68u
// the forms of the fields of a file of RPG Maker 2000, as its ruleset gives them
#define REDDO2D_FIELD_VARINT 69u
#define REDDO2D_FIELD_VARINTS 70u
#define REDDO2D_FIELD_CHARS 71u
#define REDDO2D_FIELD_UINT8S 72u
#define REDDO2D_FIELD_INT16S 73u
#define REDDO2D_FIELD_UINT32S 74u
#define REDDO2D_FIELD_COMMANDS 75u
#define REDDO2D_FIELD_MOVES 76u

// the tests of a flag, which are the kinds of its rule, in the order of their words
#define REDDO2D_TEST_TRUE 0u
#define REDDO2D_TEST_GIVEN 1u
#define REDDO2D_TEST_NONZERO 2u
#define REDDO2D_TEST_OTHER 3u
#define REDDO2D_TEST_WEIGHTED 4u
#define REDDO2D_TEST_CODE 5u
#define REDDO2D_TEST_STEPPED 6u
#define REDDO2D_TEST_BEZIER 7u
#define REDDO2D_TEST_FALSE 8u
#define REDDO2D_TEST_SIZE 9u

// the forms of a curve, which are the kinds of its rule
#define REDDO2D_RULE_ABSOLUTE 0u
#define REDDO2D_RULE_SHARE 1u

// The kinds of a row, in the order of their words: number, truth, word, text, color, dark, bone, slot, bones, names and
// animation
#define REDDO2D_RULE_NUMBER 0u
#define REDDO2D_RULE_TRUTH 1u
#define REDDO2D_RULE_WORD 2u
#define REDDO2D_RULE_TEXT 3u
#define REDDO2D_RULE_COLOR 4u
#define REDDO2D_RULE_DARK 5u
#define REDDO2D_RULE_BONE 6u
#define REDDO2D_RULE_SLOT 7u
#define REDDO2D_RULE_BONES 8u
#define REDDO2D_RULE_NAMES 9u
#define REDDO2D_RULE_ANIMATION 10u
// The kinds of a value of a command, in the order of their words. The head of rpgmaker_event.rrs tells what each gives
#define REDDO2D_RULE_SWITCH 11u
#define REDDO2D_RULE_VARIABLE 12u
#define REDDO2D_RULE_SELF 13u
#define REDDO2D_RULE_OBJECT 14u
#define REDDO2D_RULE_CELLS 15u
#define REDDO2D_RULE_PERCENT 16u
#define REDDO2D_RULE_ALPHA 17u
#define REDDO2D_RULE_SPEED 18u
#define REDDO2D_RULE_PAUSE 19u
#define REDDO2D_RULE_TURN 20u
#define REDDO2D_RULE_NUMBERS 21u
#define REDDO2D_RULE_RGBA 22u
#define REDDO2D_RULE_QUOTE 23u
#define REDDO2D_RULE_LABEL 24u
#define REDDO2D_RULE_MAP 25u
#define REDDO2D_RULE_COMMON 26u
#define REDDO2D_RULE_WORDS 27u
#define REDDO2D_RULE_PAIRS 28u
#define REDDO2D_RULE_ITEM 29u
#define REDDO2D_RULE_WEAPON 30u
#define REDDO2D_RULE_ARMOR 31u
#define REDDO2D_RULE_SECONDS 32u
#define REDDO2D_RULE_BGM 33u
#define REDDO2D_RULE_PICTURES 39u
#define REDDO2D_RULE_TILE 40u
#define REDDO2D_RULE_PLAIN 41u
#define REDDO2D_RULE_BEFORE 42u
// a number, or the name of a variable that has it
#define REDDO2D_RULE_BOUND 43u
// the 8 colors of a wang id of Tiled as one hex number, four bits for each
#define REDDO2D_RULE_NIBBLES 44u

// What changes its sign: nothing, the value of a row, or the numbers at the odd places of a list
#define REDDO2D_RULE_KEPT 0u
#define REDDO2D_RULE_NEGATED 1u
#define REDDO2D_RULE_NEGATED_ODD 2u

// A rule: its statement, the kind of a row, and its sign. Then its member in the file, and its key in reddo2d. A `nop`
// and an `err` have no member.
//
// `defaulted` is 1 where the row gives a default. `fallback` is that default as a number, a truth or a color, and
// `fallback_word` is its word. `from` is the member whose value the row takes in place of a default, empty for none.
//
// `away` is the value that it takes where the map of a transform leaves that member out. `mapped` is 1 for a timeline
// whose keys have only the mixes of that map, with a curve for each.
// `scale` is the number of the file over the number of reddo2d. `curves` is the count of the curves of a timeline.
//
// `always` is 1 for a row that goes out each time. `given` is 1 for a row whose default the import puts into the text.
// `nonessential` is 1 for a value that only the editor of the other program reads. `pointed` is one more than the build
// of the key `pointed`, 0 for none. `until` is the build where `always` ends, 0 for no end.
//
// `other` is the second name of the member, empty for none. A `skip` and a `refuse` have no key, and a `curve` has the
// key `curve`.
//
// The rules of the bytes of a record have no key. `bits` is the `when` of a field, the bits of a flag, or the number of
// a code or of a type of timeline. `from` is the `with` of a field, and `other` is its `in`. `first` is 0 for a field
// that the first record does not have, and `apart`, `vertices`, `more` and `part` are its other keys.
//
// A member of a JSON file has its layouts in `first` and `apart`. `from` is its `same`, `columns` or `path`, and
// `mapped` is 1 for `same`. `other` is its `in`, and `until` is 1 for a default in quotes.
//
// `made`, `as`, `named`, `fallen` and `unless` are the keys of a member with a form in XML. `fallen` is its `else`,
// with a text of EMBED_NULL for none. Those two lie in the text of the ruleset, as `body` does. `whole` is 1 for a
// member whose element is never `bare`.
//
// `body` is a line of a block, or the names and the values of a `begin`. It lies in the text of the ruleset, and the
// caller keeps that text as long as the rules.
//
// `limit` has the `least`, the `most` and the `whole` of the number of a row. With no limit, a row takes each
// number.
//
// `placed` is 1 for a word by its place, which is no key and has no value among those of the record.
//
// `type` is the STATEMENT_* of the value of a row, and `table` is the table of its words. `place` is the place of
// that value among the values or the texts of its record
typedef struct
{
    unsigned int statement;
    unsigned int kind;
    unsigned int negate;
    unsigned int defaulted;
    unsigned int curves;
    unsigned int mapped;
    unsigned int always;
    unsigned int given;
    unsigned int nonessential;
    unsigned int pointed;
    unsigned int until;
    unsigned int bits;
    unsigned int first;
    unsigned int apart;
    unsigned int line;
    unsigned int type;
    unsigned int table;
    unsigned int place;
    unsigned int placed;
    double fallback;
    double away;
    double scale;
    double vertices;
    double more;
    double part;
    StatementLimit limit;
    char member[REDDO2D_RULE_BYTES];
    char key[REDDO2D_RULE_BYTES];
    char fallback_word[REDDO2D_RULE_BYTES];
    char from[REDDO2D_RULE_BYTES];
    char other[REDDO2D_RULE_BYTES];
    StatementWord body;
    unsigned int made;
    unsigned int as;
    unsigned int whole;
    char named[REDDO2D_RULE_BYTES];
    StatementWord fallen;
    StatementWord unless;
} Reddo2dRule;

// A record: its name, the member of the file that holds it, the word of its type, and the second name of that member.
// Each is empty for none. Then the place of its first rule, the count of its rules, and its line. Last are the place of
// its first key, the count of its keys, and the count of its values.
//
// `bare` and `lone` are the names of the same keys, empty for none, and `body` is 1 for `body true`.
//
// `pattern` is the whole text of `at`, in the text of the ruleset. `at` is empty for a text in quotes past
// REDDO2D_RULE_BYTES, as a regular expression can be
typedef struct
{
    StatementWord pattern;
    char name[REDDO2D_RULE_BYTES];
    char at[REDDO2D_RULE_BYTES];
    char type[REDDO2D_RULE_BYTES];
    char other[REDDO2D_RULE_BYTES];
    char bare[REDDO2D_RULE_BYTES];
    char lone[REDDO2D_RULE_BYTES];
    unsigned int body;
    unsigned int first_rule;
    unsigned int rules;
    unsigned int line;
    unsigned int first_key;
    unsigned int keys;
    unsigned int values;
} Reddo2dRuleRecord;

// the values of a record at most, which have a default each
#define REDDO2D_RULE_VALUES 64u

// A ruleset as the read gives it: its name, its version, and its two tables, each with its count and its room.
// `layout_columns` and `layout_members` are the counts of its `layout`, 0 for none. `before_name` is the
// ruleset of the builds below `before`, empty for none. `uncounted` is 1 for `handles none`. `typed` and `print` are
// those of a JSON file. `open` is the line of the `begin` that the read is inside of, 0 for none.
//
// Then comes what a read of statements takes from the rows of each record (statement.h). `keys` has a key for each row
// before the first timeline of its record, and one more for the second name of its member. `defaults` has
// REDDO2D_RULE_VALUES defaults for each record, and `limits` the limits of each of those values. The place of a value
// is the count of the values before it in its record. A record with a type shares the places of the record of its name
// that has none, which comes before it.
//
// `taken` has a place for each default. A value that the text leaves out takes the value at that place, and its default
// where the place is its own
//
// `words` has the words of each record `words`, in the order of the file, with their count. A row of the kind word with
// no such record is a name
typedef struct
{
    char name[REDDO2D_RULE_BYTES];
    char version[REDDO2D_RULE_BYTES];
    unsigned int layout_columns;
    unsigned int layout_members;
    unsigned int uncounted;
    unsigned int open;
    char typed[REDDO2D_RULE_BYTES];
    double print[REDDO2D_PRINT_VALUES];
    unsigned int before;
    char before_name[REDDO2D_RULE_BYTES];
    Reddo2dRuleRecord *records;
    unsigned int records_count;
    unsigned int records_room;
    Reddo2dRule *rules;
    unsigned int rules_count;
    unsigned int rules_room;
    StatementKey *keys;
    unsigned int keys_count;
    double *defaults;
    StatementLimit *limits;
    unsigned char *taken;
    StatementWords *words;
    unsigned int words_count;
    const char **members;
} Reddo2dRules;

// The rulesets that come with the program, the `.rrs` files of the folder rulesets (bundled_file.h). The build of the
// program gives that folder to the bundler
const BundledFile *bundled_rulesets(void);
unsigned int bundled_rulesets_count(void);

// The room of the tables of the `length` bytes at `text` into `rules`, whose tables stay empty. The answer is
// REDDO2D_READ, REDDO2D_NOT_TEXT for a text with a 0 byte, or REDDO2D_TOO_LARGE past REDDO2D_FILE_BYTES
unsigned int reddo2d_rules_counted(const Reddo2dRulesCfg *args);
// the bytes of a cell that holds each table of `rules` at its room, each at the alignment of a double
unsigned long long reddo2d_rules_bytes(const Reddo2dRulesCfg *args);
// the tables of `rules` laid in the cell at `cell`, each at its room
void reddo2d_rules_laid(const Reddo2dRulesCfg *args);
// The `length` bytes at `text` read into `rules`, which the lay gave its tables. The answer is REDDO2D_READ, or one of
// these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a first line that is not `rrs 1`, a file with no name or no version, and a rule before the
//   first record.
// - REDDO2D_UNKNOWN for a statement, a kind or a key that this file does not give.
// - REDDO2D_BLOCK for an `end` with no `begin`, and for a `begin` whose `end` does not come.
// - REDDO2D_WORD_COUNT for a statement with too few words, and REDDO2D_NUMBER for a value that does not read.
// - REDDO2D_TEXT_LONG for a word past REDDO2D_RULE_BYTES.
// - REDDO2D_TWICE for a second rule of one key, or of one member with no key, in one record or one timeline.
// - REDDO2D_NAME_UNKNOWN for a `from` that names no row before it, and REDDO2D_TABLE_FULL
unsigned int reddo2d_rules_read(const Reddo2dRulesCfg *args);
// The place of the record `name` of `rules_read` at the member `at` with the type `type`, REDDO2D_NONE for none. An
// `at` or a `type` of EMBED_NULL takes each
unsigned int reddo2d_rules_record(const Reddo2dRulesCfg *args);
// The place of the rule of the key `key` in the record `record` of `rules_read`, REDDO2D_NONE for none. The rows of
// the timelines of a record are no part of it. The caller refuses a key with no rule, as the ruleset leaves it open
unsigned int reddo2d_rules_found(const Reddo2dRulesCfg *args);
// The place of the timeline of the verb `key` in the record `record` of `rules_read`, REDDO2D_NONE for none. The count
// of the rules of its keys goes into `count_out`, and those rules follow it
unsigned int reddo2d_rules_timeline(const Reddo2dRulesCfg *args);
// The ruleset `name` that comes with the program read into `rules`. Its tables take one cell of the temporary tier from
// `owner` into `cell_out`, which the caller gives back. The answer is REDDO2D_READ, REDDO2D_NAME_UNKNOWN where the
// program has no such ruleset, REDDO2D_NO_CELL, or a refusal of the read at the line in `line_out`. A refusal leaves
// no cell. With `kept` the cell is on the persistent tier, for a program that keeps the ruleset as long as it runs
unsigned int reddo2d_rules_bundled(const Reddo2dRulesCfg *args);

struct Reddo2dRulesCfg
{
    const char *text;
    unsigned int length;
    Reddo2dRules *rules;
    const Reddo2dRules *rules_read;
    void *cell;
    unsigned int *line_out;
    const char *name;
    const char *at;
    const char *type;
    const char *key;
    unsigned int record;
    unsigned int *count_out;
    const CellOwner *owner;
    void **cell_out;
    int kept;
};

typedef struct
{
    unsigned int (*counted)(const Reddo2dRulesCfg *args);
    unsigned long long (*bytes)(const Reddo2dRulesCfg *args);
    void (*laid)(const Reddo2dRulesCfg *args);
    unsigned int (*read)(const Reddo2dRulesCfg *args);
    unsigned int (*record)(const Reddo2dRulesCfg *args);
    unsigned int (*found)(const Reddo2dRulesCfg *args);
    unsigned int (*timeline)(const Reddo2dRulesCfg *args);
    unsigned int (*bundled)(const Reddo2dRulesCfg *args);
} Reddo2dRulesNs;
EMBED_TABLE_LAYOUT(Reddo2dRulesNs, counted, bytes, laid, read, record, found, timeline, bundled);
EMBED_TABLE_STORAGE Reddo2dRulesNs reddo2d_rules EMBED_UNUSED = {
    .counted = reddo2d_rules_counted,
    .bytes = reddo2d_rules_bytes,
    .laid = reddo2d_rules_laid,
    .read = reddo2d_rules_read,
    .record = reddo2d_rules_record,
    .found = reddo2d_rules_found,
    .timeline = reddo2d_rules_timeline,
    .bundled = reddo2d_rules_bundled,
};

#endif

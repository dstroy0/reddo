// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ruby_text_internal.h: what the import and the export of a text of the Marshal format share (ruby_text.h)
#ifndef REDDO2D_RUBY_TEXT_INTERNAL_H
#define REDDO2D_RUBY_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "ruby_text.h"
#include "rules.h"
#include "statement.h"

// the values inside each other, and the names of a file, at most
#define RUBY_DEPTH 64u
#define RUBY_SYMBOLS 8192u
// the bytes of the version, and of the head of a table
#define RUBY_VERSION "\x04\x08"
#define RUBY_VERSION_BYTES 2u
#define RUBY_TABLE_HEAD 20u
#define RUBY_TABLE_SIZES 3u

// The first statement: `format ruby 4.8 strings utf8`. Its last word tells what a string with no word before it is: one
// with the encoding UTF-8, or one with none
#define RUBY_FORMAT "format"
#define RUBY_NAME "ruby"
#define RUBY_EDITION "4.8"
#define RUBY_STRINGS "strings"
#define RUBY_UTF8 "utf8"
#define RUBY_BARE "bare"

// The words of the values on a line. A list on a line stands between brackets. RUBY_LABEL is before an object that
// comes again, and RUBY_LINK is that object at its second place
#define RUBY_NIL "nil"
#define RUBY_TRUE "true"
#define RUBY_FALSE "false"
#define RUBY_FLOAT "float"
#define RUBY_SYMBOL "symbol"
#define RUBY_LABEL "label"
#define RUBY_LINK "link"
#define RUBY_OPEN "["
#define RUBY_CLOSE "]"
#define RUBY_BIG "big"
#define RUBY_CLASS "class"
#define RUBY_MODULE "module"
#define RUBY_OLD "class_or_module"
#define RUBY_DOUBLES "doubles"

// the words of the values that end their line, and can have a body
#define RUBY_VALUE "value"
#define RUBY_OBJECT "object"
#define RUBY_STRUCT "struct"
#define RUBY_LIST "list"
#define RUBY_HASH "hash"
#define RUBY_STRING "string"
#define RUBY_CRLF "crlf"
#define RUBY_BYTES "bytes"
#define RUBY_PACKED "packed"
#define RUBY_TABLE "table"
#define RUBY_DUMP "dump"
#define RUBY_REGEXP "regexp"
#define RUBY_WITH "with"
#define RUBY_SUBCLASS "subclass"
#define RUBY_EXTENDED "extended"
#define RUBY_MARSHAL "marshal"
#define RUBY_DATA "data"

// the statements in a body
#define RUBY_BODY ":"
#define RUBY_END "end"
#define RUBY_ITEM "item"
#define RUBY_KEY "key"
#define RUBY_PAIR "pair"
#define RUBY_DEFAULT "default"
#define RUBY_LINE "line"
#define RUBY_PART "part"

// The settings of zlib that a packed text gives after its word: the level, the memory, the window and the strategy
#define RUBY_RECIPE 4u

#endif

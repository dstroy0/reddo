// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sprite_text_internal.h: what the import and the export of a sprite text share. That is the form of the file, the
// values of a record, and the finds in the ruleset (sprite_text_export.c). The pixel studio writes its files of
// Aseprite by them too (pixel_ase.c)
#ifndef REDDO2D_SPRITE_TEXT_INTERNAL_H
#define REDDO2D_SPRITE_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "rules.h"
#include "sprite_text.h"
#include "statement.h"
#include "xml.h"

// The words of a sprite text that are no record. SPRITE_BODY ends a statement with a body, and SPRITE_END ends the
// body. SPRITE_ROW is a row of pixels, of tiles or of bytes. SPRITE_CHUNK is a chunk as its bytes
#define SPRITE_BODY ":"
#define SPRITE_END "end"
#define SPRITE_ROW "row"
#define SPRITE_CHUNK "chunk"
// the words of a map of properties, of one property and of one element of a vector
#define SPRITE_PROPERTIES "properties"
#define SPRITE_PROPERTY "property"
#define SPRITE_ITEM "item"

// The bytes of the header of a file, of a frame and of a chunk, and their marks (docs/ase-file-specs.md of Aseprite)
#define SPRITE_FILE_HEAD 128u
#define SPRITE_FRAME_HEAD 16u
#define SPRITE_CHUNK_HEAD 6u
#define SPRITE_FILE_MARK 0xa5e0u
#define SPRITE_FRAME_MARK 0xf1fau
// the count of chunks that the first field of a frame holds at most
#define SPRITE_CHUNKS_OLD 0xffffu

// the fields of a record at most, the bytes of a row of a blob, and the colors of a row of an early palette
#define SPRITE_FIELDS 64u
#define SPRITE_BLOB_ROW 32u
#define SPRITE_COLOR_ROW 16u
// the bodies of properties inside each other at most, as Aseprite has them
#define SPRITE_DEPTH 128u

// the types of a property, each at its number in the file
#define SPRITE_TYPE_MIXED 0u
#define SPRITE_TYPE_BOOL 1u
#define SPRITE_TYPE_INT64 8u
#define SPRITE_TYPE_UINT64 9u
#define SPRITE_TYPE_FIXED 10u
#define SPRITE_TYPE_FLOAT 11u
#define SPRITE_TYPE_DOUBLE 12u
#define SPRITE_TYPE_STRING 13u
#define SPRITE_TYPE_POINT 14u
#define SPRITE_TYPE_SIZE 15u
#define SPRITE_TYPE_RECT 16u
#define SPRITE_TYPE_VECTOR 17u
#define SPRITE_TYPE_MAP 18u
#define SPRITE_TYPE_UUID 19u
#define SPRITE_TYPES 20u
// the words of the types, and the bytes of a whole number of each, 0 for a type that is none
extern const char *const sprite_type_words[SPRITE_TYPES];
extern const unsigned char sprite_type_bytes[SPRITE_TYPES];

// The form of the file: its ruleset, the bytes of a pixel, and the flags of its header
typedef struct
{
    const Reddo2dRules *rules;
    const CellOwner *owner;
    unsigned int pixel;
    unsigned int flags;
} SpriteForm;

// The values of the fields of one record, by their places. `above` is the flags of the record that holds this one
typedef struct SpriteValues SpriteValues;
struct SpriteValues
{
    const Reddo2dRuleRecord *record;
    double value[SPRITE_FIELDS];
    unsigned int above;
};

// A text that the export reads statement by statement. `line` is the place of the last one
typedef struct
{
    const char *text;
    unsigned int length;
    unsigned int at;
    unsigned int line;
} SpriteCursor;

// The ruleset `aseprite` into `rules`, whose cell goes into `cell` for the caller to give back. The answer is
// REDDO2D_READ, or a refusal of the ruleset
unsigned int sprite_text_rules(Reddo2dRules *rules, void **cell, const CellOwner *owner);
// The record at `at` with the type `type`, and the record of the statement `name` with no type. `type` is empty for
// none. EMBED_NULL is none
const Reddo2dRuleRecord *sprite_record_at(const Reddo2dRules *rules, const char *at, const char *type);
const Reddo2dRuleRecord *sprite_record_named(const Reddo2dRules *rules, StatementWord name);
// the record of the statement `name` for the value `type` of its chunk, EMBED_NULL for none
const Reddo2dRuleRecord *sprite_record_typed(const Reddo2dRules *rules, const char *name, double type);
// the value of the field `member` that `values` has so far, 0 for none
double sprite_value(const SpriteForm *form, const SpriteValues *values, const char *member);
// whether the field `rule` is there, by the bits of the value that it names
int sprite_field_held(const SpriteForm *form, const SpriteValues *values, const Reddo2dRule *rule);
// The bytes that a number of the form `kind` takes in the file, 0 for a form that is no number. Whether it has a sign
// goes into `sign`
unsigned int sprite_number_bytes(unsigned int kind, int *sign);
// The next statement of `cursor` at a depth of its own as the bytes of its chunk onto `out`. The import takes it to
// look at one chunk, and the export for each of them. The answer is REDDO2D_READ, or a refusal
unsigned int sprite_chunk_exported(const SpriteForm *form, SpriteCursor *cursor, Reddo2dShadow *out);
// the header of a file or of a frame, whose statement is next in `cursor`, as its fields onto `out`: the answer
unsigned int sprite_head_exported(const SpriteForm *form, SpriteCursor *cursor, const char *at, Reddo2dShadow *out,
                                  SpriteValues *values, int *body);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo2d.h: the bounds, the answers and the layers of reddo2d, a sprite engine. Its art is a skeleton of `bone` and
// `slot` records, baked into the regions of an atlas. Its logic is a game of objects and events. The two touch only
// through the names of the regions of an atlas. Each bound is a fact of the build. A text or a table past its bound is
// a refusal with a reason and a line (chain.c)
#ifndef REDDO2D_H
#define REDDO2D_H
#include "embed_types.h"

// The bytes of a file that a read takes. A place in a file is an unsigned int, and the 64 KiB below its end keep a
// place past the last byte from a wrap. A program with sizes of 32 bits has no room for the tables of such a file, and
// takes 64 MiB
#define REDDO2D_FILE_BYTES ((EMBED_SIZEOF(embed_word) >= 8u) ? 0xffff0000ULL : (1ULL << 26u))
// The bytes of one statement. Then the words of a statement, which hold a light or an object with each of its keys.
// Then the bytes of a dot chain with its end. Then the links of a chain, and the words between the brackets of a chain
#define REDDO2D_STATEMENT 65536u
#define REDDO2D_WORDS 512u
#define REDDO2D_CHAIN_BYTES 512u
#define REDDO2D_CHAIN_LINKS 256u
#define REDDO2D_ARGUMENTS 8u

// The records of a skeleton at most: its `bone`, `slot`, `skin`, `attachment`, constraint and `animation` records. Then
// the shapes of all of its attachments. The keys of its timelines have no bound of their own
#define REDDO2D_BONES 256u
#define REDDO2D_SLOTS 256u
#define REDDO2D_SKINS 64u
#define REDDO2D_ATTACHMENTS 1024u
#define REDDO2D_CONSTRAINTS 64u
#define REDDO2D_ANIMATIONS 1024u
#define REDDO2D_SHAPES 16384u
// The first group of the Dopesheet that is no place of a key. A key takes 7 bytes of the file at least, and thus a file
// of REDDO2D_FILE_BYTES has fewer keys than this
#define REDDO2D_KEY_GROUPS 0x80000000u
_Static_assert((REDDO2D_FILE_BYTES / 7ULL) < REDDO2D_KEY_GROUPS, "each place of a key must be below the groups");

// The images of a sequence of an attachment at most. Then the number of its first image and the digits of a number
// at most
#define REDDO2D_SEQUENCE_IMAGES 1024u
#define REDDO2D_SEQUENCE_START 99999999u
#define REDDO2D_SEQUENCE_DIGITS 9u
// A sequence of images: their count, 0 for none, the number of the first, and the least digits of a number. Last
// comes the place of the image of the setup pose, from 0
typedef struct
{
    unsigned int count;
    unsigned int start;
    unsigned int digits;
    unsigned int setup;
} Reddo2dSequence;

// The regions of an atlas at most. The pages at most are those that a bake packs, and those of an atlas that a scene
// takes. The read of an atlas takes each page of its text
#define REDDO2D_PAGES 512u
#define REDDO2D_REGIONS 32768u

// The events of a skeleton at most
#define REDDO2D_EVENTS 2048u

// The records of a game at most: its objects, its rules, its instances at once, its maps, and its sounds. A rule is a
// line of an event. Then the sounds that one step plays at most
#define REDDO2D_OBJECTS 4096u
#define REDDO2D_RULES 32768u
#define REDDO2D_INSTANCES 4096u
#define REDDO2D_MAPS 64u
#define REDDO2D_SOUNDS 64u
#define REDDO2D_SOUNDS_PLAYED 16u

// The global variables of a game at most, and the greatest number of chance that one takes, below 0 too
#define REDDO2D_GLOBALS 16384u
#define REDDO2D_CHANCE_MOST 2147483647.0

// The arrays of a game at most. Then the items of them all at once, which are their elements and the numbers of their
// structs. Then the indexes that one reference has inside each other
#define REDDO2D_ARRAYS 4096u
#define REDDO2D_ITEMS 524288u
#define REDDO2D_ELEMENT_DEPTH 4u
// the texts that the variables of a game take at most
#define REDDO2D_TEXTS 32768u

// The cutscenes of a game at most, the runs of them at once, and the calls inside one run with its first cutscene
#define REDDO2D_CUTSCENES 4096u
#define REDDO2D_CUTSCENE_RUNS 64u
#define REDDO2D_CUTSCENE_CALLS 100u
// the digits of a number that a dialog takes at most
#define REDDO2D_DIALOG_DIGITS 8u

// The lights of a game at most, and the blend styles of the lights. A freeform light with no points is a square of
// these points
#define REDDO2D_LIGHTS 64u
#define REDDO2D_LIGHT_SQUARE 4u
#define REDDO2D_STYLES 4u

// The answers of each read, bake and check. The first is a whole result. Each other is the reason of a refusal, with
// the line where it is, 0 where it names no line:
// - no cell for the tables, a file past its bytes, and a file that holds a 0 byte.
// - a statement before the head, and a statement, a chain or a word that no table of the grammar holds.
// - a statement with too many or too few words, a word that is no number, and a number past its range.
// - a text past its bound, a name that comes twice, and a name that names nothing.
// - a block left open or an `end` at the top, a result past its budget, and a table past its bound.
// - markup that does not close, or an end tag that names another element.
// - a file that does not write, and a file that does not read.
// - a sound that is no WAV, MP3 or OGG file that the read of sounds takes.
// - a bake that its caller stopped, and an export of a web page from a program with no web player.
// - an export of data with a region of shapes, which has no image.
// - a skeleton whose frame has a side or pixels past the bound of a bake
#define REDDO2D_READ 0u
#define REDDO2D_NO_CELL 1u
#define REDDO2D_TOO_LARGE 2u
#define REDDO2D_NOT_TEXT 3u
#define REDDO2D_NO_HEAD 4u
#define REDDO2D_UNKNOWN 5u
#define REDDO2D_WORD_COUNT 6u
#define REDDO2D_NUMBER 7u
#define REDDO2D_RANGE 8u
#define REDDO2D_TEXT_LONG 9u
#define REDDO2D_TWICE 10u
#define REDDO2D_NAME_UNKNOWN 11u
#define REDDO2D_BLOCK 12u
#define REDDO2D_BUDGET 13u
#define REDDO2D_TABLE_FULL 14u
#define REDDO2D_MARKUP 15u
#define REDDO2D_UNWRITTEN 16u
#define REDDO2D_UNREAD 17u
#define REDDO2D_SOUND_FORMAT 18u
#define REDDO2D_STOPPED 19u
#define REDDO2D_WEB_MISSING 20u
#define REDDO2D_NO_IMAGE 21u
#define REDDO2D_FRAME_LARGE 22u

// the place that names no record of a table
#define REDDO2D_NONE 0xffffffffu

// The layers of the compositor that a game draws on, bottom to top. They are the far tiles and the near tiles, which
// keep their pixels. Then the instances, and the tiles in front of them, which draw each frame. Then the text over the
// game, and the pointer
#define REDDO2D_LAYER_FAR 0u
#define REDDO2D_LAYER_NEAR 1u
#define REDDO2D_LAYER_INSTANCES 2u
#define REDDO2D_LAYER_FRONT 3u
#define REDDO2D_LAYER_HUD 4u
#define REDDO2D_LAYER_POINTER 5u

// the one fixed point of a game: 16.16, the pixel the place shifted right 16
#define REDDO2D_FIXED_SHIFT 16
#define REDDO2D_FIXED(pixels_) ((embed_i32)(pixels_) * (embed_i32)65536)

#endif

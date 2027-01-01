// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// music_files.h: the files of the music studio as its readers take them. A file goes whole into a cell. A name in a
// file gives a path, and a text with statements gives its lines. A sound set (tones.h) and a project (project.h) are
// such texts
#ifndef REDDO_MUSIC_FILES_H
#define REDDO_MUSIC_FILES_H
#include "embed_types.h"

#include "../reddo2d/statement.h"

#define MUSIC_PATH_BYTES 1024u

// The answers of a read: the file reads, it is not there, a line of it is no statement, or the pool has no cell. The
// answers of a reader of lines go on from MUSIC_FILE_ANSWERS
#define MUSIC_FILE_READ 0u
#define MUSIC_FILE_UNREAD 1u
#define MUSIC_FILE_LINE 2u
#define MUSIC_FILE_NO_CELL 3u
#define MUSIC_FILE_ANSWERS 4u

// The file at `path`, of `most` bytes at most, into a cell with room for one byte more. The cell is a temporary one for
// a read that ends in the call, or else a persistent one. The caller gives it back, after a refusal too
embed_u32 music_file_read(const char *path, embed_u64 most, int temporary, void **cell, embed_u64 *length);

// The folder of `base` and then the names `one` and `two` into `out` of MUSIC_PATH_BYTES bytes. Each mark of a folder
// in both names becomes that of all systems. `base` is a path of this system, where the other mark can be a letter of a
// name. The answer is 0 for a path that is too long
int music_path_joined(char *out, const char *base, StatementWord one, StatementWord two);

// `fixed`, a number of statement_fixed, times `scale`, as the nearest whole number
embed_i32 music_fixed_scaled(embed_i32 fixed, embed_i32 scale);
// the number of `word` times `scale` into `value`, from `low` up to `high`. The answer is 0 for another one
int music_number(StatementWord word, embed_i32 low, embed_i32 high, embed_i32 scale, embed_i32 *value);

// A read of the text at `path`. Its first line is the word `head` of the table `table` and the version 1, and a line
// that begins with the word `note` is a comment. `each` takes the words of each other line, and an answer that is not
// MUSIC_FILE_READ ends the read. `line` is the line of the last statement, from 1
typedef struct
{
    const char *path;
    embed_u32 table;
    embed_u32 head;
    embed_u32 note;
    embed_u32 (*each)(void *context, const StatementWord *words, embed_u32 count);
    void *context;
    embed_u32 line;
} MusicText;

// the lines of `text` through its reader. The answer is a MUSIC_FILE_*, or the one of the reader that ended the read
embed_u32 music_text_read(MusicText *text);

#endif

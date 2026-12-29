// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_pattern.h: a path of the command line that names several files of one folder, as Spine 4.3 takes one. The last
// part of the path has the wildcards: `*` is any characters, and `?` is any one character (reddo_pattern.c)
#ifndef REDDO_PATTERN_H
#define REDDO_PATTERN_H
#include "base/bounds/bounds.h"
#include "platform/platform_pool.h"

// the bytes of a name of a file at most, with its end
#define REDDO_PATTERN_NAME 256u

typedef struct ReddoPatternCfg ReddoPatternCfg;

// The files that a path names: its folder, and the names there in their order with their count. The names are a cell of
// the owner of the call, EMBED_NULL for none
typedef struct
{
    char folder[PATH_MAX_LEN];
    char (*names)[REDDO_PATTERN_NAME];
    unsigned int count;
} ReddoPatternFiles;

// 1 where the last part of the path `path` has a wildcard
int reddo_pattern_is(const ReddoPatternCfg *args);
// The files that `path` names into `files_out`: those of a pattern, or each file of a folder. A file goes in where its
// name ends in one of the `ends` texts at `ends_read`, whatever their case. With 0 `ends`, each file goes in.
//
// The caller gives back the cell of the names. 1, or 0 where the folder does not open, where the path is too long, and
// where the pool has no room
int reddo_pattern_listed(const ReddoPatternCfg *args);
// The path of the file `at` of `files` into `path` of PATH_MAX_LEN bytes. 1, or 0 where it is too long
int reddo_pattern_path(const ReddoPatternFiles *files, unsigned int at, char *path);

struct ReddoPatternCfg
{
    const char *path;
    const char *const *ends_read;
    unsigned int ends;
    ReddoPatternFiles *files_out;
    const CellOwner *owner;
};

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_files.h: the files that a play and a bake read. They come from the disk. Where a program opened a pack, the
// files under the root of the pack come from there (game_pack.h). A program that makes a pack hears of each file that a
// read opens (game_files.c)
#ifndef REDDO2D_GAME_FILES_H
#define REDDO2D_GAME_FILES_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"

typedef struct Reddo2dGameFilesCfg Reddo2dGameFilesCfg;

// A holder of files in place of the disk. `holds` is 1 for a path that it answers for, and the other calls then answer
// as those below. An EMBED_NULL `holds` holds no path. `heard` takes the path of each file that a read opened on the
// disk, EMBED_NULL for none
typedef struct
{
    int (*holds)(const char *path);
    int (*size)(const Reddo2dGameFilesCfg *args);
    int (*read)(const Reddo2dGameFilesCfg *args);
    int (*read_at)(const Reddo2dGameFilesCfg *args);
    int (*listed)(const Reddo2dGameFilesCfg *args);
    void (*heard)(const char *path);
} Reddo2dGameFilesOver;

// the holder `over` set for the process, EMBED_NULL for the disk alone. No play and no bake runs at that time
void reddo2d_game_files_over(const Reddo2dGameFilesCfg *args);
// the bytes of the file at `path` into `bytes_out`, as platform_file_size
int reddo2d_game_files_size(const Reddo2dGameFilesCfg *args);
// the time of the last change of the file at `path` into `changed_out`, as platform_file_modified. That of a pack is 0
int reddo2d_game_files_modified(const Reddo2dGameFilesCfg *args);
// The file at `path` into `out` of `capacity` bytes, and its bytes into `bytes_out`, as platform_file_read. Where
// `unheard` is 1, the holder does not hear of the read
int reddo2d_game_files_read(const Reddo2dGameFilesCfg *args);
// `capacity` bytes of the file from its byte `from`, as platform_file_read_at
int reddo2d_game_files_read_at(const Reddo2dGameFilesCfg *args);
// each entry of the folder at `path` given to `each` with `context`, as platform_folder_listed
int reddo2d_game_files_listed(const Reddo2dGameFilesCfg *args);

struct Reddo2dGameFilesCfg
{
    const Reddo2dGameFilesOver *over;
    const char *path;
    unsigned long long *bytes_out;
    unsigned long long *changed_out;
    void *out;
    unsigned long long capacity;
    unsigned long long from;
    unsigned int unheard;
    PlatformFolderEntry each;
    void *context;
};

typedef struct
{
    void (*over)(const Reddo2dGameFilesCfg *args);
    int (*size)(const Reddo2dGameFilesCfg *args);
    int (*modified)(const Reddo2dGameFilesCfg *args);
    int (*read)(const Reddo2dGameFilesCfg *args);
    int (*read_at)(const Reddo2dGameFilesCfg *args);
    int (*listed)(const Reddo2dGameFilesCfg *args);
} Reddo2dGameFilesNs;
EMBED_TABLE_LAYOUT(Reddo2dGameFilesNs, over, size, modified, read, read_at, listed);
EMBED_TABLE_STORAGE Reddo2dGameFilesNs reddo2d_game_files EMBED_UNUSED = {
    .over = reddo2d_game_files_over,
    .size = reddo2d_game_files_size,
    .modified = reddo2d_game_files_modified,
    .read = reddo2d_game_files_read,
    .read_at = reddo2d_game_files_read_at,
    .listed = reddo2d_game_files_listed,
};

#endif

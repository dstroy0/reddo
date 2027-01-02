// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_files.h: the files of a page of the web player. A browser gives a page no disk. Thus the page holds its files in
// itself, and the script gives each of them to the module once (web_player.c).
//
// The body of the system answers each read of a file and each list of a folder from this table (web_platform.c). A file
// has the path that the reader asks for, byte for byte. The files of one folder come one after the other
#ifndef WEB_FILES_H
#define WEB_FILES_H
#include "platform/platform_pool.h"

// the most files of a page, and the bytes of a path with its end
#define WEB_FILES 4096u
#define WEB_FILE_PATH 256u

typedef struct WebFilesCfg WebFilesCfg;

// A file: its path, and its `size` bytes in a cell of the persistent tier with room for `room`. The page needs each of
// them until it closes or takes the file away. A row with an empty path has no file, and the next new file takes it
typedef struct
{
    char path[WEB_FILE_PATH];
    unsigned char *bytes;
    embed_word size;
    embed_word room;
    const CellOwner *owner;
} WebFile;

// The file `path` with room for `size` bytes put after the last one. The answer is the room, which the caller fills. It
// is EMBED_NULL for a full table, for a path past its bound, and for a pool with no cell
unsigned char *web_files_added(const WebFilesCfg *args);
// The `size` bytes at `data` written into the file `path` from its byte `at`. A file that the page does not have begins
// empty, and a file grows with its bytes. The bytes between its end and `at` become 0. The place of the bytes of a file
// can change with a growth. 1, or 0 for a refusal of web_files_added
int web_files_written(const WebFilesCfg *args);
// the file `path` cut to its first `size` bytes: 1, or 0 where the page has no such file or it is shorter
int web_files_cut(const WebFilesCfg *args);
// the file `path` taken out of the page, and its cell given back: 1, or 0 where the page has none
int web_files_removed(const WebFilesCfg *args);
// the file at `path`, or EMBED_NULL where the page has none
const WebFile *web_files_found(const WebFilesCfg *args);
// Each file and each folder in the folder `path` given to `each` with `context`, as platform_folder_listed gives them.
// The answer is 1, or 0 where no file is in that folder
int web_files_listed(const WebFilesCfg *args);

struct WebFilesCfg
{
    const char *path;
    const void *data;
    embed_word at;
    embed_word size;
    const CellOwner *owner;
    void (*each)(void *context, const char *name, int folder);
    void *context;
};

typedef struct
{
    unsigned char *(*added)(const WebFilesCfg *args);
    int (*written)(const WebFilesCfg *args);
    int (*cut)(const WebFilesCfg *args);
    int (*removed)(const WebFilesCfg *args);
    const WebFile *(*found)(const WebFilesCfg *args);
    int (*listed)(const WebFilesCfg *args);
} WebFilesNs;
EMBED_TABLE_LAYOUT(WebFilesNs, added, written, cut, removed, found, listed);
EMBED_TABLE_STORAGE WebFilesNs web_files EMBED_UNUSED = {
    .added = web_files_added,
    .written = web_files_written,
    .cut = web_files_cut,
    .removed = web_files_removed,
    .found = web_files_found,
    .listed = web_files_listed,
};

#endif

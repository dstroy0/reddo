// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_files.c: the table of the files of a page (web_files.h). The page gives a file once, and a read looks for it by
// its path. A folder is there where the path of a file begins with it. The list gives each inner folder at the first of
// its files, wherever the others stand
#include "web_files.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the files of the page and their count, in the order of their calls
static WebFile s_files[WEB_FILES];
static unsigned int s_files_count;

// the row of the file at `path`, or EMBED_NULL
static WebFile *web_file_row(const char *path)
{
    WebFile *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < s_files_count); at += 1u)
    {
        const int same =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_files[at].path, .other = path, .cap = WEB_FILE_PATH);
        found = same ? &s_files[at] : EMBED_NULL;
    }
    return found;
}

unsigned char *web_files_added(const WebFilesCfg *args)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = WEB_FILE_PATH);
    WebFile *const left = web_file_row("");
    if (((left == EMBED_NULL) && (s_files_count >= WEB_FILES)) || (length == 0u) || (length >= WEB_FILE_PATH))
    {
        return EMBED_NULL;
    }
    // a file with no byte takes a cell of one byte
    unsigned char *const bytes = g_platform_guard->persistent_buf_alloc(args->size + 1u, args->owner);
    if (bytes == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    WebFile *const file = (left != EMBED_NULL) ? left : &s_files[s_files_count];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = file->path, .src = args->path, .bytes = length + 1u);
    file->bytes = bytes;
    file->size = args->size;
    file->room = args->size + 1u;
    file->owner = args->owner;
    s_files_count += (left != EMBED_NULL) ? 0u : 1u;
    return bytes;
}

int web_files_written(const WebFilesCfg *args)
{
    WebFile *file = web_file_row(args->path);
    const embed_word end = args->at + args->size;
    if ((end < args->at) || ((file == EMBED_NULL) && (EMBED_CALL(web_files_added, WebFilesCfg, .path = args->path,
                                                                 .owner = args->owner) == EMBED_NULL)))
    {
        return 0;
    }
    file = (file != EMBED_NULL) ? file : web_file_row(args->path);
    if (end > file->room)
    {
        // twice the room, as the next write comes after this one
        const embed_word room = (end > (file->room * 2u)) ? end : (file->room * 2u);
        // Explicit cast takes the cell as bytes
        unsigned char *const grown =
            (unsigned char *)platform_cell_grown(file->bytes, file->size, room, platform_owner_place(file->owner), 0);
        if (grown == EMBED_NULL)
        {
            return 0;
        }
        file->bytes = grown;
        file->room = room;
    }
    if (args->at > file->size)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = file->bytes + file->size, .bytes = args->at - file->size, .val = 0u);
    }
    if (args->size != 0u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = file->bytes + args->at, .src = args->data, .bytes = args->size);
    }
    file->size = (end > file->size) ? end : file->size;
    return 1;
}

int web_files_cut(const WebFilesCfg *args)
{
    WebFile *const file = web_file_row(args->path);
    if ((file == EMBED_NULL) || (file->size < args->size))
    {
        return 0;
    }
    file->size = args->size;
    return 1;
}

int web_files_removed(const WebFilesCfg *args)
{
    WebFile *const file = (args->path[0] != '\0') ? web_file_row(args->path) : EMBED_NULL;
    if (file == EMBED_NULL)
    {
        return 0;
    }
    g_platform_guard->buf_release(file->bytes, file->owner);
    *file = (WebFile){.bytes = EMBED_NULL};
    return 1;
}

const WebFile *web_files_found(const WebFilesCfg *args)
{
    return (args->path[0] != '\0') ? web_file_row(args->path) : EMBED_NULL;
}

// whether a file before the row `row` is in the folder of the first `bytes` bytes of its path
static int web_folder_listed(unsigned int row, embed_word bytes)
{
    int listed = 0;
    for (unsigned int at = 0u; !listed && (at < row); at += 1u)
    {
        listed = EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_files[at].path, .other = s_files[row].path,
                            .bytes = bytes + 1u) == 0;
    }
    return listed;
}

int web_files_listed(const WebFilesCfg *args)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = WEB_FILE_PATH);
    int there = 0;
    for (unsigned int at = 0u; (length != 0u) && (length < WEB_FILE_PATH) && (at < s_files_count); at += 1u)
    {
        const char *const path = s_files[at].path;
        if ((EMBED_CALL(memor.cmp, MemoriaCfg, .src = path, .other = args->path, .bytes = length) != 0) ||
            (path[length] != '/'))
        {
            continue;
        }
        there = 1;
        const char *const name = path + length + 1u;
        const char *const slash =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = name, .cap = WEB_FILE_PATH - length - 1u, .byte = '/');
        if (slash == EMBED_NULL)
        {
            args->each(args->context, name, 0);
            continue;
        }
        // the slash lies after the name, inside the path
        const embed_word bytes = (embed_word)(slash - name);
        if (!web_folder_listed(at, length + 1u + bytes))
        {
            char inner[WEB_FILE_PATH];
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = inner, .src = name, .bytes = bytes);
            inner[bytes] = '\0';
            args->each(args->context, inner, 1);
        }
    }
    return there;
}

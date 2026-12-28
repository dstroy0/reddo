// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_files.c: the table of the files of a page (web_files.h). The page gives a file once, and a read looks for it by
// its path. A folder is there where the path of a file begins with it. The files of a folder of a folder stand
// together, and thus the list gives each inner folder at the first of its files
#include "web_files.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the files of the page and their count, in the order of their calls
static WebFile s_files[WEB_FILES];
static unsigned int s_files_count;

unsigned char *web_files_added(const WebFilesCfg *args)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = WEB_FILE_PATH);
    if ((s_files_count >= WEB_FILES) || (length == 0u) || (length >= WEB_FILE_PATH))
    {
        return EMBED_NULL;
    }
    // a file with no byte takes a cell of one byte
    unsigned char *const bytes = g_platform_guard->persistent_buf_alloc(args->size + 1u, args->owner);
    if (bytes == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    WebFile *const file = &s_files[s_files_count];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = file->path, .src = args->path, .bytes = length + 1u);
    file->bytes = bytes;
    file->size = args->size;
    s_files_count += 1u;
    return bytes;
}

const WebFile *web_files_found(const WebFilesCfg *args)
{
    const WebFile *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < s_files_count); at += 1u)
    {
        const int same =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_files[at].path, .other = args->path, .cap = WEB_FILE_PATH);
        found = same ? &s_files[at] : EMBED_NULL;
    }
    return found;
}

int web_files_listed(const WebFilesCfg *args)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = WEB_FILE_PATH);
    char inner[WEB_FILE_PATH] = "";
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
        const int again = (inner[bytes] == '\0') &&
                          (EMBED_CALL(memor.cmp, MemoriaCfg, .src = inner, .other = name, .bytes = bytes) == 0);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = inner, .src = name, .bytes = bytes);
        inner[bytes] = '\0';
        if (!again)
        {
            args->each(args->context, inner, 1);
        }
    }
    return there;
}

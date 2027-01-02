// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shadow.c: the whole text of a file in a shadow file (shadow.h)
#include "shadow.h"
#include "base/bounds/bounds.h"
#include "base/pool/pool.h"
#include "memoria_operor/memoria_operor.h"
#include "reddo2d.h"
#include "statement.h"
#include "text/file_paging/file_paging.h"

// the folder of the shadows, and the bytes of a stage
#define SHADOW_FOLDER "assets"
#define SHADOW_STAGE 16384u

// the path of the file of `shadow` into `path`, which holds PATH_MAX_LEN. 1, or 0 where the system has no folder for it
static int shadow_path(const Reddo2dShadow *shadow, char *path)
{
    // no two shadows of a process are at one place, and thus the place is a number of its own
    return EMBED_CALL(file_paging_shadow_named, FilePagingNameCfg, .name = SHADOW_FOLDER,
                      .number = (unsigned long long)(embed_address)shadow, .path = path);
}

// the flush of the line: the `size` bytes at `bytes` into the file after those before them
static int shadow_flushed(void *context, const char *bytes, embed_word size)
{
    // Explicit cast reads the context as the shadow that the begin gave
    Reddo2dShadow *const shadow = (Reddo2dShadow *)context;
    char path[PATH_MAX_LEN];
    const unsigned long long at = shadow->line.flushed;
    if (((at + size) >= REDDO2D_FILE_BYTES) || !shadow_path(shadow, path))
    {
        return 0;
    }
    const int put =
        shadow->filed ? platform_file_written_at(path, at, bytes, size) : platform_file_written(path, bytes, size);
    shadow->filed = shadow->filed || put;
    return put;
}

static void shadow_unviewed(Reddo2dShadow *shadow)
{
    if (shadow->view != EMBED_NULL)
    {
        platform_file_unmapped(shadow->view, shadow->view_size);
        shadow->view = EMBED_NULL;
    }
}

void reddo2d_shadow_begun(Reddo2dShadow *shadow, const CellOwner *owner)
{
    *shadow = (Reddo2dShadow){.owner = owner};
    shadow->stage = (char *)g_platform_guard->temporary_buf_alloc(SHADOW_STAGE, owner);
    // a line with no stage takes no byte, and the text is then not whole
    shadow->line = mmgr_line_over(shadow->stage, (shadow->stage != EMBED_NULL) ? SHADOW_STAGE : 0u);
    shadow->line.flush = shadow_flushed;
    shadow->line.context = shadow;
}

unsigned long long reddo2d_shadow_size(const Reddo2dShadow *shadow)
{
    const VerbaLinea *const line = &shadow->line;
    // a full line has its capacity less one
    const embed_word staged =
        (line->at < line->capacity) ? line->at : ((line->capacity != 0u) ? (line->capacity - 1u) : 0u);
    return (unsigned long long)line->flushed + staged;
}

const char *reddo2d_shadow_bytes(Reddo2dShadow *shadow)
{
    char path[PATH_MAX_LEN];
    VerbaLinea *const line = &shadow->line;
    shadow_unviewed(shadow);
    if (!mmgr_line_ok(line))
    {
        return EMBED_NULL;
    }
    if (line->flushed == 0u)
    {
        // the line keeps one byte of its stage for the 0
        shadow->stage[line->at] = '\0';
        return shadow->stage;
    }
    // the 0 goes after the text in the file, and the next flush goes over it
    const int whole = ((line->at == 0u) || (mmgr_line_flush(line) != EMBED_FALSE)) && shadow_path(shadow, path) &&
                      platform_file_written_at(path, line->flushed, "", 1ULL);
    shadow->view = whole ? platform_file_mapped(path, &shadow->view_size) : EMBED_NULL;
    // Explicit cast reads the bytes of the file as those of a text
    return (const char *)shadow->view;
}

int reddo2d_shadow_read(const Reddo2dShadow *shadow, unsigned long long offset, void *into, unsigned long long count)
{
    const unsigned long long size = reddo2d_shadow_size(shadow);
    const unsigned long long flushed = shadow->line.flushed;
    if ((offset > size) || (count > (size - offset)))
    {
        return 0;
    }
    // the part in the file, then the part in the stage
    const unsigned long long before = (offset < flushed) ? (flushed - offset) : 0ULL;
    const unsigned long long filed = (before < count) ? before : count;
    if (filed != 0ULL)
    {
        char path[PATH_MAX_LEN];
        unsigned long long got = 0ULL;
        if (!shadow_path(shadow, path) || !platform_file_read_at(path, offset, into, filed, &got) || (got != filed))
        {
            return 0;
        }
    }
    if (filed != count)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = (char *)into + filed,
                   .src = shadow->stage + (offset + filed - flushed), .bytes = (embed_word)(count - filed));
    }
    return 1;
}

int reddo2d_shadow_rewritten(Reddo2dShadow *shadow, unsigned long long offset, const void *from,
                             unsigned long long count)
{
    const unsigned long long size = reddo2d_shadow_size(shadow);
    const unsigned long long flushed = shadow->line.flushed;
    if ((offset > size) || (count > (size - offset)))
    {
        return 0;
    }
    const unsigned long long before = (offset < flushed) ? (flushed - offset) : 0ULL;
    const unsigned long long filed = (before < count) ? before : count;
    if (filed != 0ULL)
    {
        char path[PATH_MAX_LEN];
        if (!shadow_path(shadow, path) || !platform_file_written_at(path, offset, from, filed))
        {
            return 0;
        }
    }
    if (filed != count)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = shadow->stage + (offset + filed - flushed),
                   .src = (const char *)from + filed, .bytes = (embed_word)(count - filed));
    }
    return 1;
}

void reddo2d_shadow_cut(Reddo2dShadow *shadow, unsigned long long size)
{
    const unsigned long long held = reddo2d_shadow_size(shadow);
    const unsigned long long kept = (size < held) ? size : held;
    VerbaLinea *const line = &shadow->line;
    shadow_unviewed(shadow);
    // the file keeps its later bytes, and the next flush goes over them
    line->at = (kept > line->flushed) ? (embed_word)(kept - line->flushed) : 0u;
    line->flushed = (kept < line->flushed) ? (embed_word)kept : line->flushed;
}

void reddo2d_shadow_reset(Reddo2dShadow *shadow)
{
    reddo2d_shadow_cut(shadow, 0ULL);
}

void reddo2d_shadow_ended(Reddo2dShadow *shadow)
{
    char path[PATH_MAX_LEN];
    shadow_unviewed(shadow);
    if (shadow->filed && shadow_path(shadow, path))
    {
        (void)platform_file_removed(path);
    }
    if (shadow->stage != EMBED_NULL)
    {
        g_platform_guard->buf_release(shadow->stage, shadow->owner);
    }
    *shadow = (Reddo2dShadow){.line = mmgr_line_over(EMBED_NULL, 0u)};
}

void reddo2d_shadows_swept(void)
{
    EMBED_CALL(file_paging_shadows_swept, FilePagingNameCfg, .name = SHADOW_FOLDER);
}

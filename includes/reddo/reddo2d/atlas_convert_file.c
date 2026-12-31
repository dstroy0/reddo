// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_file.c: the image files that a text names, each as a page of its own in the atlas of a game
// (atlas_convert_internal.h). The images of Defold and of Ren'Py go this way
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text_internal.h"

// the bytes of a path of an image at most, its end among them
#define FILE_PATH 1024u

static int file_order(const void *one, const void *other)
{
    // Explicit casts read the two records as the sort gives them
    const AtlasFile *const first = (const AtlasFile *)one;
    const AtlasFile *const second = (const AtlasFile *)other;
    const unsigned int least = (first->path.length < second->path.length) ? first->path.length : second->path.length;
    const embed_iword bytes =
        EMBED_CALL(memor.cmp, MemoriaCfg, .src = first->path.text, .other = second->path.text, .bytes = least);
    const int length = (first->path.length > second->path.length) - (first->path.length < second->path.length);
    return (bytes != 0) ? ((bytes > 0) ? 1 : -1) : length;
}

unsigned int atlas_file_page(const AtlasFile *files, unsigned int count, StatementWord path)
{
    const AtlasFile wanted = {.path = path};
    unsigned int low = 0u;
    unsigned int high = count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = file_order(&files[middle], &wanted) < 0;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const int is = (low < count) && (file_order(&files[low], &wanted) == 0);
    return is ? files[low].page : REDDO2D_NONE;
}

// The page of the file `file` with its size from the caller, by the first of the folders of `search` that has it. Its
// name goes from the folder of the atlas. The answer is REDDO2D_READ, REDDO2D_NO_IMAGE, or REDDO2D_TEXT_LONG
static unsigned int file_page_put(const AtlasSearch *search, AtlasFile *file, Reddo2dAtlas *atlas)
{
    char path[FILE_PATH];
    unsigned int up = 0u;
    unsigned int width = 0u;
    unsigned int height = 0u;
    int found = 0;
    file->page = REDDO2D_NONE;
    for (unsigned int at = 0u; !found && (at < search->folders_count); at += 1u)
    {
        VerbaLinea whole = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&whole, search->folders[at]);
        godot_plain_put(&whole, file->path);
        if (mmgr_line_finish(&whole) == 0u)
        {
            return REDDO2D_TEXT_LONG;
        }
        found = (search->args->sized != EMBED_NULL) &&
                search->args->sized(search->args->context, path, &up, &width, &height);
    }
    if (!found)
    {
        return REDDO2D_NO_IMAGE;
    }
    Reddo2dAtlasPage *const page = &atlas->pages[atlas->pages_count];
    *page = (Reddo2dAtlasPage){.width = width,
                               .height = height,
                               .format = REDDO2D_ATLAS_RGBA8888,
                               .filter_min = REDDO2D_ATLAS_NEAREST,
                               .filter_mag = REDDO2D_ATLAS_NEAREST};
    VerbaLinea line = mmgr_line_over(page->name, EMBED_SIZEOF(page->name));
    for (unsigned int at = 0u; at < up; at += 1u)
    {
        mmgr_line_put(&line, "../");
    }
    const int upward =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = path, .cap = FILE_PATH, .other = ATLAS_UPWARD) != 0;
    mmgr_line_put(&line, path + (upward ? (EMBED_SIZEOF(ATLAS_UPWARD) - 1u) : ((path[0] == '/') ? 1u : 0u)));
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    file->page = atlas->pages_count;
    atlas->pages_count += 1u;
    return REDDO2D_READ;
}

unsigned int atlas_files_paged(const AtlasSearch *search, AtlasFile *files, unsigned int *count, Reddo2dAtlas *atlas,
                               unsigned int *line)
{
    unsigned int kept = 0u;
    unsigned int answer = REDDO2D_READ;
    if (statement_sorted(files, *count, EMBED_SIZEOF(AtlasFile), file_order, search->args->owner) == REDDO2D_NONE)
    {
        return REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < *count); at += 1u)
    {
        if ((kept == 0u) || (file_order(&files[kept - 1u], &files[at]) != 0))
        {
            files[kept] = files[at];
            answer = file_page_put(search, &files[kept], atlas);
            *line = files[kept].line;
            answer = ((answer != REDDO2D_READ) && search->missing) ? REDDO2D_READ : answer;
            kept += 1u;
        }
    }
    *count = kept;
    return answer;
}

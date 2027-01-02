// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_asset_shadow.c: the output of an import or an export in a shadow file (reddo.h). The shadows are those of
// file_paging, in a folder of their own. The system pages the bytes in as a reader comes to them, and thus an output of
// any length takes no memory of the program
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "text/file_paging/file_paging.h"

// the folder of the shadows, and the number of the one that is open. An import and an export have one at a time
#define ASSET_SHADOWS "assets"
#define ASSET_SHADOW 0ULL

VerbaLinea *reddo_shadow_begun(ReddoShadow *shadow)
{
    *shadow = (ReddoShadow){.file = EMBED_NULL};
    // a process that stopped left its shadow there
    EMBED_CALL(file_paging_shadows_swept, FilePagingNameCfg, .name = ASSET_SHADOWS);
    if (EMBED_CALL(file_paging_shadow_named, FilePagingNameCfg, .name = ASSET_SHADOWS, .number = ASSET_SHADOW,
                   .path = shadow->path))
    {
        shadow->file = platform_file_open(shadow->path, "wb");
    }
    return (shadow->file != EMBED_NULL) ? platform_file_line(shadow->file) : EMBED_NULL;
}

int reddo_shadow_read(ReddoShadow *shadow)
{
    const int whole = platform_file_close(shadow->file) == 0;
    shadow->file = EMBED_NULL;
    return whole && (reddo_asset_read(shadow->path, &shadow->bytes, &shadow->size) == REDDO2D_READ);
}

void reddo_shadow_ended(ReddoShadow *shadow)
{
    if (shadow->file != EMBED_NULL)
    {
        (void)platform_file_close(shadow->file);
    }
    if (shadow->bytes != EMBED_NULL)
    {
        reddo_asset_read_ended(shadow->bytes, shadow->size);
    }
    if (shadow->path[0] != '\0')
    {
        (void)platform_file_removed(shadow->path);
    }
    *shadow = (ReddoShadow){.file = EMBED_NULL};
}

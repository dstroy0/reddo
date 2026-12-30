// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_project.c: the read of the files of a project of GameMaker (map_project.h). The project file has the end `.yyp`.
// A look at the folder of the project finds it at the first read that needs it
#include "map_project.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_files.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"
#include "verba_scribo/verba_linea.h"

int reddo2d_map_project_found(const Reddo2dMapProjectCfg *args)
{
    Reddo2dMapProject *const project = args->project;
    // the folder of the room goes to the last mark of its path
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = REDDO2D_ART_PATH);
    const char *const slash =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = args->path, .cap = length, .byte = 0x2f);
    const char *const back =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = args->path, .cap = length, .byte = 0x5c);
    const char *const last = ((slash == EMBED_NULL) || ((back != EMBED_NULL) && (back > slash))) ? back : slash;
    VerbaLinea line = mmgr_line_over(project->folder, REDDO2D_ART_PATH);
    // the mark lies inside the path
    (void)mmgr_line_put_n(&line, args->path, (last != EMBED_NULL) ? (embed_word)((last - args->path) + 1) : 0u);
    mmgr_line_put(&line, args->beside ? "" : "../../");
    project->name[0] = 0;
    project->owner = args->owner;
    return mmgr_line_finish(&line) != 0u;
}

// the entry `name` of the folder of the project `context`, kept where it is a project file
static void project_entry(void *context, const char *name, int folder)
{
    static const char s_end[] = ".yyp";
    // Explicit cast reads the context as the project that the listing gave
    Reddo2dMapProject *const project = (Reddo2dMapProject *)context;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_ART_PATH);
    const embed_word end = EMBED_SIZEOF(s_end) - 1u;
    if (!folder && (length > end) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name + (length - end), .other = s_end, .cap = REDDO2D_ART_PATH))
    {
        (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = project->name, .src = name, .cap = REDDO2D_ART_PATH);
    }
}

int reddo2d_map_project_file(void *context, const char *path, char **bytes, embed_word *size)
{
    // Explicit cast reads the context as the project that the caller gave
    Reddo2dMapProject *const project = (Reddo2dMapProject *)context;
    char own[REDDO2D_ART_PATH];
    const int whole = path[0] != 0;
    *bytes = EMBED_NULL;
    *size = 0u;
    if (!whole && (project->name[0] == 0))
    {
        (void)EMBED_CALL(reddo2d_game_files.listed, Reddo2dGameFilesCfg, .path = project->folder, .each = project_entry,
                         .context = project);
    }
    VerbaLinea line = mmgr_line_over(own, EMBED_SIZEOF(own));
    mmgr_line_put(&line, project->folder);
    mmgr_line_put(&line, whole ? path : project->name);
    unsigned long long count = 0ULL;
    if ((mmgr_line_finish(&line) == 0u) ||
        !EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = own, .bytes_out = &count) ||
        (count == 0ULL) || (count >= REDDO2D_FILE_BYTES))
    {
        return 0;
    }
    // a file below its bound has a size that an embed_word holds
    char *const cell = (char *)g_platform_guard->temporary_buf_alloc((embed_word)count, project->owner);
    if (cell == EMBED_NULL)
    {
        return 0;
    }
    if (!EMBED_CALL(reddo2d_game_files.read, Reddo2dGameFilesCfg, .path = own, .out = cell, .capacity = count,
                    .bytes_out = &count))
    {
        g_platform_guard->buf_release(cell, project->owner);
        return 0;
    }
    *bytes = cell;
    *size = (embed_word)count;
    return 1;
}

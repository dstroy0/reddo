// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_export_merge.c: the maps of Tiled of a project of LDtk back into that project at the command line. `reddo
// export world.map <folder> ldtk <maps>` reads each map `<maps>/<level>.tmx` and writes the project with their changes
// into the folder (map_merge.h). A level with no map there stays as it is. A level with a file of its own gets that
// file too
#include "../../includes/reddo/reddo2d/json_text.h"
#include "../../includes/reddo/reddo2d/map_merge.h"
#include "../../includes/reddo/reddo2d/map_project.h"
#include "../../includes/reddo/reddo2d/map_text.h"
#include "reddo.h"
#include "reddo_started.h"

// What the merge asks for: the files of the project, the folder that takes the files, and that of the maps. The project
// comes first, as the read of a file takes its place
typedef struct
{
    Reddo2dMapProject project;
    const char *folder;
    const char *maps;
} MergeFiles;

// the path `<folder>/<name><end>` into `out` of PATH_MAX_LEN bytes: 1, or 0 for one past its bound
static int merge_path(char *out, const char *folder, const char *name, const char *end)
{
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    mmgr_line_put(&line, folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

int reddo_map_text_read(const char *path, char **bytes, embed_word *size)
{
    const char *file = EMBED_NULL;
    unsigned long long length = 0ULL;
    const unsigned int loaded = reddo_asset_read(path, &file, &length);
    if (loaded != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, loaded);
    }
    PlatformText text;
    PlatformText notes;
    unsigned int line = 0u;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES
    unsigned int answer = REDDO2D_READ;
    if (reddo_asset_tiled_json(path))
    {
        PlatformText json;
        unsigned int root = 0u;
        platform_text_begun(&json, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        answer = EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = file,
                            .length = (unsigned int)length, .program = REDDO2D_JSON_TILED, .text_out = &json,
                            .notes_out = &notes, .owner = g_reddo_owner, .root_out = &root, .line_out = &line);
        const char *const words = (answer == REDDO2D_READ) ? platform_text_bytes(&json) : EMBED_NULL;
        answer = ((answer == REDDO2D_READ) && (words == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
        // the text is below REDDO2D_FILE_BYTES, its bound
        answer = (answer == REDDO2D_READ)
                     ? reddo_asset_tiled_put(words, (unsigned int)platform_text_size(&json), &text, &notes, &line)
                     : answer;
        platform_text_ended(&json);
    }
    else
    {
        answer = EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = file, .length = (unsigned int)length,
                            .text_out = &text, .notes_out = &notes, .owner = g_reddo_owner, .line_out = &line);
    }
    reddo_asset_read_ended(file, length);
    const embed_word taken = (embed_word)platform_text_size(&text);
    *bytes = (answer == REDDO2D_READ) ? (char *)g_platform_guard->temporary_buf_alloc(taken + 1u, g_reddo_owner)
                                      : EMBED_NULL;
    const int read = (*bytes != EMBED_NULL) && platform_text_read(&text, 0ULL, *bytes, taken);
    *size = taken;
    platform_text_ended(&notes);
    platform_text_ended(&text);
    return read || reddo_file_refused(path, line, (answer != REDDO2D_READ) ? answer : REDDO2D_NO_CELL);
}

// The map text of the level `name` from its file of Tiled. It is `map` of map_merge.h
static int merge_map(void *context, const char *name, char **bytes, embed_word *size)
{
    // Explicit cast reads the context as the files that the export gave
    const MergeFiles *const files = (const MergeFiles *)context;
    char path[PATH_MAX_LEN];
    unsigned long long length = 0ULL;
    if (!merge_path(path, files->maps, name, ".tmx") || !platform_file_size(path, &length))
    {
        return 0;
    }
    return reddo_map_text_read(path, bytes, size) ? 1 : -1;
}

// The `length` bytes at `bytes` as the file at `path`. The answer is REDDO2D_READ, or a refusal
static unsigned int merge_file_written(const char *path, const char *bytes, unsigned int length)
{
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    const int written = reddo_asset_path_cut(path, folder, name) && platform_folder_made(folder) &&
                        platform_file_written(path, bytes, length);
    return written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

// the file of a level with one of its own, which is `level` of map_merge.h
static int merge_level_written(void *context, const char *path, const char *text, unsigned int length)
{
    // Explicit cast reads the context as the files that the export gave
    const MergeFiles *const files = (const MergeFiles *)context;
    char out[PATH_MAX_LEN];
    unsigned int line = 0u;
    char part[PATH_MAX_LEN];
    (void)platform_folder_made(files->folder);
    // each folder of the path comes before the one in it
    const embed_word length_path = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN);
    embed_word at = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = path, .cap = length_path, .other = "/");
    while (at < length_path)
    {
        VerbaLinea inner = mmgr_line_over(part, EMBED_SIZEOF(part));
        mmgr_line_put(&inner, files->folder);
        mmgr_line_ch(&inner, '/');
        (void)mmgr_line_put_n(&inner, path, at);
        if (mmgr_line_finish(&inner) != 0u)
        {
            (void)platform_folder_made(part);
        }
        at += 1u;
        at += EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = path + at, .cap = length_path - at, .other = "/");
    }
    const unsigned int answer =
        merge_path(out, files->folder, path, "") ? merge_file_written(out, text, length) : REDDO2D_TEXT_LONG;
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

int reddo_project_merged(const char *path, const char *folder, const char *maps)
{
    const char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int line = 0u;
    unsigned int changes = 0u;
    MergeFiles files = {.folder = folder, .maps = maps};
    unsigned int answer = reddo_asset_read(path, &bytes, &size);
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    const int found = EMBED_CALL(reddo2d_map_project.found, Reddo2dMapProjectCfg, .path = path,
                                 .project = &files.project, .owner = g_reddo_owner, .beside = 1);
    // the file is below REDDO2D_FILE_BYTES
    answer = found ? EMBED_CALL(reddo2d_map_merge.merged, Reddo2dMapMergeCfg, .map = merge_map,
                                .file = reddo2d_map_project_file, .level = merge_level_written, .context = &files,
                                .text = bytes, .length = (unsigned int)size, .text_out = &text, .notes_out = &notes,
                                .changes_out = &changes, .owner = g_reddo_owner, .line_out = &line)
                   : REDDO2D_TEXT_LONG;
    // the result can go over the file that it came from
    reddo_asset_read_ended(bytes, size);
    reddo_asset_notes_said(path, &notes);
    char base[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char out[PATH_MAX_LEN];
    const int named = reddo_asset_path_cut(path, base, name);
    const char *const point = EMBED_CALL(
        cellul.chr_last, CatenaFinitaCfg, .src = name,
        .cap = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES), .byte = '.');
    if (named && (point != EMBED_NULL))
    {
        // the point lies inside the name
        name[point - name] = '\0';
    }
    const char *const result = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    if (answer == REDDO2D_READ)
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        answer = (result == EMBED_NULL) ? REDDO2D_NO_CELL
                 : (named && merge_path(out, folder, name, ".ldtk"))
                     ? merge_file_written(out, result, (unsigned int)platform_text_size(&text))
                     : REDDO2D_TEXT_LONG;
    }
    platform_text_ended(&notes);
    platform_text_ended(&text);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_export_level.c: a project of LDtk or a room of GameMaker as files of Tiled at the command line. `reddo export
// world.map <folder> tiled` writes a file for each level (map_convert.h), with the name of the level.
//
// The values of a grid of LDtk have a color each. Their image goes beside the maps, `<project>.<layer>.png`
#include "../../includes/reddo/reddo2d/map_convert.h"
#include "../../includes/reddo/reddo2d/map_project.h"
#include "../../includes/reddo/reddo2d/map_text.h"
#include "../../includes/reddo/reddo2d/png_write.h"
#include "reddo.h"
#include "reddo_started.h"

// What the conversion of a level asks for: the files of its project, and the folder that takes the images. The project
// comes first, as the read of a file takes its place
typedef struct
{
    Reddo2dMapProject project;
    const char *folder;
} LevelFiles;

// The `size` bytes at `bytes` as the file `name` with the end `end` in the folder `folder`, which the call makes. The
// answer is REDDO2D_READ, or a refusal
static unsigned int level_file_written(const char *folder, const char *name, const char *end, const void *bytes,
                                       unsigned long long size)
{
    char out[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(out, EMBED_SIZEOF(out));
    mmgr_line_put(&line, folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, end);
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    return (platform_folder_made(folder) && platform_file_written(out, bytes, size)) ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

// The `count` colors at `colors` as an image with a square of `size` pixels for each. It is `picture` of map_convert.h
static int level_picture(void *context, const char *name, const embed_u32 *colors, unsigned int count,
                         unsigned int size)
{
    // Explicit cast reads the context as the files that the export gave
    const LevelFiles *const files = (const LevelFiles *)context;
    const unsigned int width = count * size;
    const unsigned int pitch = EMBED_CALL(raster_pitch, RasterWidthCfg, .width = width);
    const unsigned long long bound = EMBED_CALL(reddo2d_png.bound, Reddo2dPngCfg, .width = width, .height = size);
    if (bound == 0ULL)
    {
        return 0;
    }
    Color *const pixels =
        (Color *)g_platform_guard->temporary_buf_alloc(((embed_word)pitch * size) * EMBED_SIZEOF(Color), g_reddo_owner);
    // the bound of an image below REDDO2D_PNG_SIDE fits a size
    unsigned char *const file = g_platform_guard->temporary_buf_alloc((embed_word)bound, g_reddo_owner);
    int written = (pixels != EMBED_NULL) && (file != EMBED_NULL);
    if (written)
    {
        Raster raster = {.width = width, .height = size, .pixels = pixels, .clip = {0, 0, (int)width, (int)size}};
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            // a side of the image is below REDDO2D_PNG_SIDE, which an int holds
            EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = &raster,
                       .rect = {(int)(at * size), 0, (int)size, (int)size}, .color = colors[at]);
        }
        unsigned long long bytes = 0ULL;
        written =
            (EMBED_CALL(reddo2d_png.written, Reddo2dPngCfg, .width = width, .height = size, .raster = &raster,
                        .out = file, .room = bound, .size_out = &bytes, .owner = g_reddo_owner) == REDDO2D_READ) &&
            (level_file_written(files->folder, name, "", file, bytes) == REDDO2D_READ);
    }
    if (file != EMBED_NULL)
    {
        g_platform_guard->buf_release(file, g_reddo_owner);
    }
    if (pixels != EMBED_NULL)
    {
        g_platform_guard->buf_release(pixels, g_reddo_owner);
    }
    return written;
}

int reddo_levels_exported(const char *path, const char *folder, const char *bytes, unsigned int length,
                          const char *version)
{
    unsigned int count = 1u;
    unsigned int answer = REDDO2D_READ;
    unsigned int line = 0u;
    char base[PATH_MAX_LEN];
    char values[REDDO2D_CHAIN_BYTES];
    LevelFiles files = {.folder = folder};
    const int roomed = EMBED_CALL(reddo2d_map_convert.roomed, Reddo2dMapConvertCfg, .text = bytes, .length = length);
    const int found = EMBED_CALL(reddo2d_map_project.found, Reddo2dMapProjectCfg, .path = path,
                                 .project = &files.project, .owner = g_reddo_owner, .beside = !roomed);
    // the images have the name of the project with no end
    const int named = reddo_asset_path_cut(path, base, values);
    const char *const point = EMBED_CALL(
        cellul.chr_last, CatenaFinitaCfg, .src = values,
        .cap = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = values, .cap = REDDO2D_CHAIN_BYTES), .byte = '.');
    if (named && (point != EMBED_NULL))
    {
        // the point lies inside the name
        values[point - values] = '\0';
    }
    for (unsigned int level = 0u; named && (answer == REDDO2D_READ) && (level < count); level += 1u)
    {
        PlatformText map;
        PlatformText notes;
        PlatformText file;
        char name[REDDO2D_CHAIN_BYTES];
        platform_text_begun(&map, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        answer =
            EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .text = bytes, .length = length, .level = level,
                       .text_out = &map, .notes_out = &notes, .name_out = name, .count_out = &count,
                       .file = found ? reddo2d_map_project_file : EMBED_NULL, .picture = level_picture,
                       .values = values, .context = &files, .owner = g_reddo_owner, .line_out = &line);
        // a level with no file to read has a note, and the others go on
        const int left = answer == REDDO2D_UNKNOWN;
        const char *text = (answer == REDDO2D_READ) ? platform_text_bytes(&map) : EMBED_NULL;
        answer = ((answer == REDDO2D_READ) && (text == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
        if (answer == REDDO2D_READ)
        {
            unsigned int root = 0u;
            // the map is below REDDO2D_FILE_BYTES, its bound
            answer = EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = text,
                                .length = (unsigned int)platform_text_size(&map), .version = version, .text_out = &file,
                                .notes_out = &notes, .owner = g_reddo_owner, .root_out = &root, .line_out = &line);
            text = (answer == REDDO2D_READ) ? platform_text_bytes(&file) : EMBED_NULL;
            answer = ((answer == REDDO2D_READ) && (text == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
        }
        reddo_asset_notes_said(path, &notes);
        answer = (answer == REDDO2D_READ) ? level_file_written(folder, name, ".tmx", text, platform_text_size(&file))
                                          : answer;
        answer = left ? REDDO2D_READ : answer;
        platform_text_ended(&file);
        platform_text_ended(&notes);
        platform_text_ended(&map);
    }
    answer = named ? answer : REDDO2D_TEXT_LONG;
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

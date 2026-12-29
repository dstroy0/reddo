// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_files.c: each read of a file of a game, from the holder of the process or from the disk (game_files.h)
#include "game_files.h"

// The holder of the process. A program sets it once, before its play begins, and each read takes it
static const Reddo2dGameFilesOver *s_over;

// whether the holder answers for `path`
static int files_held(const char *path)
{
    return (s_over != EMBED_NULL) && (s_over->holds != EMBED_NULL) && s_over->holds(path);
}

// the holder told of the path of `args`, a file that a read opened on the disk where `read` is 1. The answer is `read`
static int files_heard(const Reddo2dGameFilesCfg *args, int read)
{
    if (read && (args->unheard == 0u) && (s_over != EMBED_NULL) && (s_over->heard != EMBED_NULL))
    {
        s_over->heard(args->path);
    }
    return read;
}

void reddo2d_game_files_over(const Reddo2dGameFilesCfg *args)
{
    s_over = args->over;
}

int reddo2d_game_files_size(const Reddo2dGameFilesCfg *args)
{
    return files_held(args->path) ? s_over->size(args) : platform_file_size(args->path, args->bytes_out);
}

int reddo2d_game_files_modified(const Reddo2dGameFilesCfg *args)
{
    if (!files_held(args->path))
    {
        return platform_file_modified(args->path, args->changed_out);
    }
    unsigned long long bytes = 0ULL;
    const Reddo2dGameFilesCfg sized = {.path = args->path, .bytes_out = &bytes};
    *args->changed_out = 0ULL;
    return s_over->size(&sized);
}

int reddo2d_game_files_read(const Reddo2dGameFilesCfg *args)
{
    return files_held(args->path)
               ? s_over->read(args)
               : files_heard(args, platform_file_read(args->path, args->out, args->capacity, args->bytes_out));
}

int reddo2d_game_files_read_at(const Reddo2dGameFilesCfg *args)
{
    return files_held(args->path) ? s_over->read_at(args)
                                  : files_heard(args, platform_file_read_at(args->path, args->from, args->out,
                                                                            args->capacity, args->bytes_out));
}

int reddo2d_game_files_listed(const Reddo2dGameFilesCfg *args)
{
    return files_held(args->path) ? s_over->listed(args)
                                  : platform_folder_listed(args->path, args->each, args->context);
}

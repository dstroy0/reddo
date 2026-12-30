// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_project.h: the files of the project of GameMaker that a room is in, for its conversion (map_convert.h). The files
// come from the disk or from a pack, as those of a game do (game_files.h)
#ifndef REDDO2D_MAP_PROJECT_H
#define REDDO2D_MAP_PROJECT_H
#include "art.h"
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"

typedef struct Reddo2dMapProjectCfg Reddo2dMapProjectCfg;

// A project: its folder with a mark at its end, and the name of its project file. The name is empty until a read looks
// for it. `owner` is the owner of the cells of its files
typedef struct
{
    char folder[REDDO2D_ART_PATH];
    char name[REDDO2D_ART_PATH];
    const CellOwner *owner;
} Reddo2dMapProject;

// The project of the room at `path` into `project`. A room is in a folder of its own in the folder `rooms` of the
// project. With `beside` the project is in the folder of the file at `path`, as that of LDtk. 1, or 0 for a path past
// its bound
int reddo2d_map_project_found(const Reddo2dMapProjectCfg *args);
// The file at `path` of the project `context`, or its project file for an empty path, as `file` of map_convert.h gives
// it
int reddo2d_map_project_file(void *context, const char *path, char **bytes, embed_word *size);

struct Reddo2dMapProjectCfg
{
    const char *path;
    Reddo2dMapProject *project;
    const CellOwner *owner;
    int beside;
};

typedef struct
{
    int (*found)(const Reddo2dMapProjectCfg *args);
    int (*file)(void *context, const char *path, char **bytes, embed_word *size);
} Reddo2dMapProjectNs;
EMBED_TABLE_LAYOUT(Reddo2dMapProjectNs, found, file);
EMBED_TABLE_STORAGE Reddo2dMapProjectNs reddo2d_map_project EMBED_UNUSED = {
    .found = reddo2d_map_project_found,
    .file = reddo2d_map_project_file,
};

#endif

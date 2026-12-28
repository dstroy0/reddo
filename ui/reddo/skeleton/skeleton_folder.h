// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_folder.h: the edits of the folders of the tree, as in Spine. They are New Folder, Rename of a folder, and a
// move of records into another folder. A folder is the first part of the names of its records (tree_folder.h). Thus
// each edit gives new names to records. The calls hold no state (skeleton_folder.c).
//
// The path of a folder has its last slash, and the path of the group itself is empty
#ifndef REDDO_SKELETON_FOLDER_H
#define REDDO_SKELETON_FOLDER_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_run.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonFolderCfg ReddoSkeletonFolderCfg;

// A move of records into another folder. First come the run of the text and the nodes with their count. `lead` is the
// node whose kind each moved node has, and the skin at `plain` stays.
//
// `from` is the path of the folder that moves, and each of its records keeps its name after the first `strip` bytes. A
// EMBED_NULL takes each record out of its own folder. `to` is the path that takes the place of those bytes. With
// `grows`, a new folder in the folder of `lead` takes the records. `given` is the whole new name of `lead` alone,
// EMBED_NULL for none.
//
// `followed` is the name of a record of the kind of `lead`, and `followed_out` takes its name after the move, empty for
// a name that stays. `path_out` takes the path of the folder that the records have after the move
typedef struct
{
    ReddoSkeletonRun run;
    const unsigned int *nodes;
    unsigned int count;
    unsigned int lead;
    unsigned int plain;
    const char *from;
    unsigned int strip;
    const char *to;
    int grows;
    const char *given;
    const char *followed;
    char followed_out[REDDO2D_CHAIN_BYTES];
    char path_out[REDDO2D_CHAIN_BYTES];
} ReddoSkeletonFolderRead;

// the run of a move, a use of a ReddoSkeletonFolderRead for skeleton_run.h. A name that cannot stand moves nothing
void reddo_skeleton_folder_moved(const Reddo2dSkeleton *skeleton, void *context);
// The path of a new folder of the records of the kind `kind` into `path_out`. The path `path` loses the digits at its
// end and takes the first number from 2 that no folder has. With `free` at 1, `path` itself comes first. 1, or 0 where
// the path is too long
int reddo_skeleton_folder_vacant(const ReddoSkeletonFolderCfg *args);
// 1 where `name` is the path of a folder with no last slash: each part of it has a name
int reddo_skeleton_folder_named(const ReddoSkeletonFolderCfg *args);
// The path that a record takes in the gap over the row `to` of the tree, into `path_out`. `above` is the row on show
// over the gap, and `level` is the depth of the pointer. A gap at the end of a folder is in the folder, or outside it
// with the pointer at a smaller depth
void reddo_skeleton_folder_dropped(const ReddoSkeletonFolderCfg *args);

struct ReddoSkeletonFolderCfg
{
    const Reddo2dSkeleton *skeleton_read;
    unsigned int kind;
    const char *path;
    int free;
    char *path_out;
    const char *name;
    const ReddoSkeletonTreeRow *rows_read;
    unsigned int count;
    unsigned int above;
    unsigned int to;
    unsigned int level;
};

typedef struct
{
    void (*moved)(const Reddo2dSkeleton *skeleton, void *context);
    int (*vacant)(const ReddoSkeletonFolderCfg *args);
    int (*named)(const ReddoSkeletonFolderCfg *args);
    void (*dropped)(const ReddoSkeletonFolderCfg *args);
} ReddoSkeletonFolderNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFolderNs, moved, vacant, named, dropped);
EMBED_TABLE_STORAGE ReddoSkeletonFolderNs reddo_skeleton_folder EMBED_UNUSED = {
    .moved = reddo_skeleton_folder_moved,
    .vacant = reddo_skeleton_folder_vacant,
    .named = reddo_skeleton_folder_named,
    .dropped = reddo_skeleton_folder_dropped,
};

#endif

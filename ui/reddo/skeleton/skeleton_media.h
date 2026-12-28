// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_media.h: the files under the nodes Images and Audio of the tree. The skeleton names a folder for each node
// (media_files.h). The lists stay read between two reads of the text while the paths stay the same. Refresh, and a
// change of a file beside the skeleton, read them again (skeleton_media.c)
#ifndef REDDO_SKELETON_MEDIA_H
#define REDDO_SKELETON_MEDIA_H
#include "../../../includes/reddo/reddo2d/media_files.h"

typedef struct ReddoSkeletonMediaCfg ReddoSkeletonMediaCfg;

// What the two nodes show, in the order of REDDO2D_MEDIA_*. First come the files, a bit for each file that the
// skeleton uses, and a bit for each file in the selection. Then come the path of the node as the text has it, and 1 for
// each node with Limit scanning on. Last are a bit for each attachment with no image, and one for each event with no
// sound. Each is EMBED_NULL where a list does not have each file of its folder
typedef struct
{
    const Reddo2dMediaFiles *files[REDDO2D_MEDIA_KINDS];
    const unsigned long long *used[REDDO2D_MEDIA_KINDS];
    const unsigned long long *lit[REDDO2D_MEDIA_KINDS];
    const char *paths[REDDO2D_MEDIA_KINDS];
    unsigned int limited[REDDO2D_MEDIA_KINDS];
    const unsigned long long *images_missing;
    const unsigned long long *sounds_missing;
    // the PSD files of the skeleton, with a bit for each one that is not at its path
    const Reddo2dPsd *psds;
    unsigned int psds_count;
    unsigned long long psds_missing;
    // a bit for each file under Images that the last import of one of them wrote
    const unsigned long long *psds_images;
} ReddoSkeletonMediaShown;

// The lists as the text of `skeleton_read` has them. The folder of the skeleton file is `folder`. A list reads again
// where its path or `folder` is another one, or after a refresh. The look for each PSD file goes the same way. `owner`
// has the cells of the lists up to the end
void reddo_skeleton_media_followed(const ReddoSkeletonMediaCfg *args);
// what the nodes show, into `shown_out`
void reddo_skeleton_media_shown(const ReddoSkeletonMediaCfg *args);
// Limit scanning of the node `kind` turned. Its list reads again at the next call of `followed`
void reddo_skeleton_media_limited(const ReddoSkeletonMediaCfg *args);
// The file `place` of the node `kind` put into the selection with `on`, or taken out of it. A new list has no selection
void reddo_skeleton_media_lit(const ReddoSkeletonMediaCfg *args);
// each file of the two nodes out of the selection
void reddo_skeleton_media_unlit(const ReddoSkeletonMediaCfg *args);
// each list read again at the next call of `followed`
void reddo_skeleton_media_refreshed(const ReddoSkeletonMediaCfg *args);
// the lists given back, for a file that closes
void reddo_skeleton_media_ended(const ReddoSkeletonMediaCfg *args);
// The path `path` of a folder into `path_out`, of REDDO2D_CHAIN_BYTES. A folder inside `folder` gives its path from
// there, and another folder its whole path. 1, or 0 for a path that a skeleton cannot name
int reddo_skeleton_media_relative(const ReddoSkeletonMediaCfg *args);
// The name that a skeleton gives the image at the whole path `path`, into `path_out` of REDDO2D_CHAIN_BYTES. That is
// its path from the folder of Images with no `.png`. 1, or 0 for a file that is not a PNG file in that folder
int reddo_skeleton_media_named(const ReddoSkeletonMediaCfg *args);

struct ReddoSkeletonMediaCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const char *folder;
    unsigned int kind;
    unsigned int place;
    int on;
    const char *path;
    char *path_out;
    ReddoSkeletonMediaShown *shown_out;
    const CellOwner *owner;
};

typedef struct
{
    void (*followed)(const ReddoSkeletonMediaCfg *args);
    void (*shown)(const ReddoSkeletonMediaCfg *args);
    void (*limited)(const ReddoSkeletonMediaCfg *args);
    void (*lit)(const ReddoSkeletonMediaCfg *args);
    void (*unlit)(const ReddoSkeletonMediaCfg *args);
    void (*refreshed)(const ReddoSkeletonMediaCfg *args);
    void (*ended)(const ReddoSkeletonMediaCfg *args);
    int (*relative)(const ReddoSkeletonMediaCfg *args);
    int (*named)(const ReddoSkeletonMediaCfg *args);
} ReddoSkeletonMediaNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonMediaNs, followed, shown, limited, lit, unlit, refreshed, ended, relative, named);
EMBED_TABLE_STORAGE ReddoSkeletonMediaNs reddo_skeleton_media EMBED_UNUSED = {
    .followed = reddo_skeleton_media_followed,
    .shown = reddo_skeleton_media_shown,
    .limited = reddo_skeleton_media_limited,
    .lit = reddo_skeleton_media_lit,
    .unlit = reddo_skeleton_media_unlit,
    .refreshed = reddo_skeleton_media_refreshed,
    .ended = reddo_skeleton_media_ended,
    .relative = reddo_skeleton_media_relative,
    .named = reddo_skeleton_media_named,
};

#endif

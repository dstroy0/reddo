// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_preview_name.h: the names of the animations that the tracks of the Preview play. An edit of the text gives a
// new skeleton, and each track finds its animations there by these names. The calls hold no state
// (skeleton_preview_name.c)
#ifndef REDDO_SKELETON_PREVIEW_NAME_H
#define REDDO_SKELETON_PREVIEW_NAME_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "../../../includes/reddo/reddo2d/state.h"
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoSkeletonPreviewNameCfg ReddoSkeletonPreviewNameCfg;

// the name of the animation of each entry of a track, with a 0 at its end. An empty animation has an empty name
typedef char ReddoSkeletonPreviewNames[REDDO2D_TRACK_ENTRIES][REDDO2D_CHAIN_BYTES];

// The name of the animation of each entry of `state_read` in `skeleton_read` into `names`, which has room for
// REDDO2D_TRACKS tracks. With `skeleton_read` EMBED_NULL, each name is empty
void reddo_skeleton_preview_name_kept(const ReddoSkeletonPreviewNameCfg *args);
// Each entry of `state` put on the animation of `skeleton_read` with its name at `names_read`. An entry with no
// animation of that name plays an empty animation
void reddo_skeleton_preview_name_found(const ReddoSkeletonPreviewNameCfg *args);

struct ReddoSkeletonPreviewNameCfg
{
    const Reddo2dState *state_read;
    Reddo2dState *state;
    const Reddo2dSkeleton *skeleton_read;
    ReddoSkeletonPreviewNames *names;
    const ReddoSkeletonPreviewNames *names_read;
};

typedef struct
{
    void (*kept)(const ReddoSkeletonPreviewNameCfg *args);
    void (*found)(const ReddoSkeletonPreviewNameCfg *args);
} ReddoSkeletonPreviewNameNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPreviewNameNs, kept, found);
EMBED_TABLE_STORAGE ReddoSkeletonPreviewNameNs reddo_skeleton_preview_name EMBED_UNUSED = {
    .kept = reddo_skeleton_preview_name_kept,
    .found = reddo_skeleton_preview_name_found,
};

#endif
